#include "pch.h"
#include "PhysicsMgr.h"
#include "TimeMgr.h"
#include "LevelMgr.h"
#include "AssetMgr.h"
#include "RenderMgr.h"

#include "Level.h"
#include "GameObject.h"
#include "components.h"


namespace forest
{
using namespace physx;

static physx::PxFilterFlags contactReportFilterShader(PxFilterObjectAttributes attributes0, PxFilterData filterData0,
                                                      PxFilterObjectAttributes attributes1, PxFilterData filterData1, PxPairFlags& pairFlags,
                                                      const void* constantBlock, PxU32 constantBlockSize)
{
    // mutual layer-mask check: each side must allow the other's category
    if ((filterData0.word0 & filterData1.word1) && (filterData1.word0 & filterData0.word1))
    {
        if (PxFilterObjectIsTrigger(attributes0) || PxFilterObjectIsTrigger(attributes1))
        {
            pairFlags = PxPairFlag::eTRIGGER_DEFAULT;
        }
        else
        {
            // request enter/stay/exit contact notifications
            pairFlags =
                PxPairFlag::eCONTACT_DEFAULT | PxPairFlag::eNOTIFY_TOUCH_FOUND | PxPairFlag::eNOTIFY_TOUCH_PERSISTS | PxPairFlag::eNOTIFY_TOUCH_LOST;
        }

        pairFlags |= PxPairFlag::eDETECT_CCD_CONTACT | PxPairFlag::eNOTIFY_TOUCH_CCD;

        return PxFilterFlag::eDEFAULT;
    }

    return PxFilterFlag::eSUPPRESS;
}

void CollisionCallback::onContact(const physx::PxContactPairHeader& pairHeader, const physx::PxContactPair* pairs, physx::PxU32 nbPairs)
{
    Collider* pColliderA = (Collider*)pairs->shapes[0]->userData;
    Collider* pColliderB = (Collider*)pairs->shapes[1]->userData;

    if (pairs->events.isSet(PxPairFlag::eNOTIFY_TOUCH_FOUND))
    {
        pColliderA->OnCollisionEnter(pColliderB);
        pColliderB->OnCollisionEnter(pColliderA);
    }

    if (pairs->events.isSet(PxPairFlag::eNOTIFY_TOUCH_PERSISTS))
    {
        pColliderA->OnCollisionStay(pColliderB);
        pColliderB->OnCollisionStay(pColliderA);
    }

    if (pairs->events.isSet(PxPairFlag::eNOTIFY_TOUCH_LOST))
    {
        pColliderA->OnCollisionExit(pColliderB);
        pColliderB->OnCollisionExit(pColliderA);
    }
}

void CollisionCallback::onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count)
{
    for (PxU32 i = 0; i < count; i++)
    {
        Collider* pColliderA = (Collider*)(pairs + i)->triggerShape->userData;
        Collider* pColliderB = (Collider*)(pairs + i)->otherShape->userData;

        if (PxPairFlag::eNOTIFY_TOUCH_FOUND & (pairs + i)->status)
        {
            pColliderA->OnTriggerEnter(pColliderB);
            pColliderB->OnTriggerEnter(pColliderA);

            // track active trigger pairs for per-tick OnTriggerStay dispatch
            PhysicsMgr::GetInst()->m_listTrigger.push_back(make_pair(pColliderA, pColliderB));
        }

        if (PxPairFlag::eNOTIFY_TOUCH_LOST & (pairs + i)->status)
        {
            pColliderA->OnTriggerExit(pColliderB);
            pColliderB->OnTriggerExit(pColliderA);
        }
    }
}

void ControllerHitCallback::onShapeHit(const physx::PxControllerShapeHit& hit)
{
    float PPM = PhysicsMgr::GetInst()->GetPPM();

    ControllerColliderHit HitResult;
    HitResult.Collider = (Collider*)hit.shape->userData;
    HitResult.Controller = (CharacterController*)hit.controller->getUserData();
    HitResult.MoveDirection = hit.dir;
    HitResult.MoveLength = hit.length * PPM;
    HitResult.Normal = hit.worldNormal;
    HitResult.Point = Vec3((float)hit.worldPos.x, (float)hit.worldPos.y, (float)hit.worldPos.z);
    HitResult.Point *= PPM;

    HitResult.Controller->OnControllerColliderHit(HitResult);
    HitResult.Collider->OnControllerColliderHit(HitResult);
}

PhysicsMgr::PhysicsMgr()
    : m_allocator()
    , m_errorCallback()
    , m_foundation(NULL)
    , m_physics(NULL)
    , m_dispatcher(NULL)
    , m_scene(NULL)
    , m_pvd(NULL)
    , m_controllerMgr(NULL)
    , m_vecPhysicsObj{}
    , m_callbackInst()
    , m_controllerHitCallback()
    , m_matrix{}
    , m_accumulator(0.f)
    , m_stepSize(0.01666f) // 1.f / 60.f
    , m_gravity(Vec3(0.f, -9.81f, 0.f))
    , m_pPM(1.f)
    , m_listTrigger{}
{
    EnableAllLayer();
}

PhysicsMgr::~PhysicsMgr()
{
    OnPhysicsStop();
}

void PhysicsMgr::tick()
{
    if (nullptr == m_scene || m_vecPhysicsObj.empty())
        return;

    // fixed-timestep accumulator for stable simulation
    m_accumulator += DT;
    while (m_accumulator >= m_stepSize)
    {
        m_accumulator -= m_stepSize;

        m_scene->simulate(m_stepSize);
        m_scene->fetchResults(true);

        // TriggerStay Event
        std::list<std::pair<Collider*, Collider*>>::iterator iter = m_listTrigger.begin();
        while (iter != m_listTrigger.end())
        {
            if (0 >= iter->first->m_triggerCount || 0 >= iter->second->m_triggerCount)
            {
                iter = m_listTrigger.erase(iter);
                continue;
            }

            iter->first->OnTriggerStay(iter->second);
            iter->second->OnTriggerStay(iter->first);
            ++iter;
        }

        // write simulated actor poses back to game-object Transforms
        PxU32 nbActors = m_scene->getNbActors(PxActorTypeFlag::eRIGID_DYNAMIC | PxActorTypeFlag::eRIGID_STATIC);
        std::vector<PxRigidActor*> actors(nbActors);
        m_scene->getActors(PxActorTypeFlag::eRIGID_DYNAMIC | PxActorTypeFlag::eRIGID_STATIC, reinterpret_cast<PxActor**>(&actors[0]), nbActors);

        for (PxU32 i = 0; i < nbActors; i++)
        {
            if (!actors[i]->is<PxRigidDynamic>())
                continue;

            // skip the dynamic actor owned by a CharacterController (handled below)
            if (nullptr == actors[i]->userData)
                continue;

            GameObject* obj = (GameObject*)actors[i]->userData;
            Transform* pTr = obj->GetTransform();

            const PxMat44 ActorPose(actors[i]->getGlobalPose());
            Matrix SimulatedMat = Matrix(ActorPose.front());

            // decompose simulated world matrix into TRS
            Vec3 Translation, Rotation, Scale;
            ImGuizmo::DecomposeMatrixToComponents(*SimulatedMat.m, Translation, Rotation, Scale);

            // PhysX uses meters; convert back to engine units
            Translation *= m_pPM;
            Rotation.ToRadian();

            // delta vs current world pose
            Vec3 vPosOffset = pTr->GetWorldPos() - Translation;
            Vec3 vRotOffset = pTr->GetWorldRotation() - Rotation;

            // apply the delta to local space (preserves parent hierarchy)
            pTr->SetLocalPos(pTr->GetLocalPos() - vPosOffset);
            pTr->SetLocalRotation(pTr->GetLocalRotation() - vRotOffset);
        }

        // Character Controller
        PxU32 nbControllers = m_controllerMgr->getNbControllers();
        for (PxU32 i = 0; i < nbControllers; i++)
        {
            PxController* pPxController = m_controllerMgr->getController(i);
            CharacterController* pCharacterController = (CharacterController*)pPxController->getUserData();
            Transform* pTr = pCharacterController->GetTransform();

            PxVec3d PxPos = pPxController->getPosition();
            Vec3 vPosOffset = Vec3((float)PxPos.x, (float)PxPos.y, (float)PxPos.z);
            vPosOffset -= (pTr->GetWorldRatio() * pCharacterController->m_center) / m_pPM;
            vPosOffset *= m_pPM;
            vPosOffset = pTr->GetWorldPos() - vPosOffset;

            pTr->SetLocalPos(pTr->GetLocalPos() - vPosOffset);
        }
    }
}

void PhysicsMgr::OnPhysicsStart()
{
    m_foundation = PxCreateFoundation(PX_PHYSICS_VERSION, m_allocator, m_errorCallback);

    m_pvd = PxCreatePvd(*m_foundation);
    PxPvdTransport* transport = PxDefaultPvdSocketTransportCreate(PVD_HOST, 5425, 10);
    m_pvd->connect(*transport, PxPvdInstrumentationFlag::eALL);

    m_physics = PxCreatePhysics(PX_PHYSICS_VERSION, *m_foundation, PxTolerancesScale(), true, m_pvd);

    PxSceneDesc sceneDesc(m_physics->getTolerancesScale());
    sceneDesc.gravity = m_gravity;
    m_dispatcher = PxDefaultCpuDispatcherCreate(2);
    sceneDesc.cpuDispatcher = m_dispatcher;
    sceneDesc.filterShader = contactReportFilterShader;  // layer-mask filter
    sceneDesc.simulationEventCallback = &m_callbackInst; // contact/trigger callbacks
    sceneDesc.flags |= PxSceneFlag::eENABLE_CCD;

    m_scene = m_physics->createScene(sceneDesc);

    PxPvdSceneClient* pvdClient = m_scene->getScenePvdClient();
    if (pvdClient)
    {
        pvdClient->setScenePvdFlag(PxPvdSceneFlag::eTRANSMIT_CONSTRAINTS, true);
        pvdClient->setScenePvdFlag(PxPvdSceneFlag::eTRANSMIT_CONTACTS, true);
        pvdClient->setScenePvdFlag(PxPvdSceneFlag::eTRANSMIT_SCENEQUERIES, true);
    }

    m_controllerMgr = PxCreateControllerManager(*m_scene);

    // walk the level hierarchy and register every object with the PhysX scene
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    for (UINT i = 0; i < LAYER_MAX; i++)
    {
        const vector<GameObject*>& vecParentObj = pCurLevel->GetLayer(i)->GetParentObjects();

        for (const auto& ParentObj : vecParentObj)
        {
            list<GameObject*> queue;
            queue.push_back(ParentObj);

            while (!queue.empty())
            {
                GameObject* pObject = queue.front();
                queue.pop_front();

                const vector<GameObject*>& vecChildObj = pObject->GetChildObject();

                for (size_t i = 0; i < vecChildObj.size(); ++i)
                {
                    queue.push_back(vecChildObj[i]);
                }

                AddPhysicsObject(pObject);
            }
        }
    }
}

void PhysicsMgr::OnPhysicsStop()
{
    PX_RELEASE(m_controllerMgr);
    PX_RELEASE(m_scene);
    PX_RELEASE(m_dispatcher);
    PX_RELEASE(m_physics);
    if (m_pvd)
    {
        PxPvdTransport* transport = m_pvd->getTransport();
        m_pvd->release();
        m_pvd = NULL;
        PX_RELEASE(transport);
    }
    PX_RELEASE(m_foundation);

    // clear runtime handles cached on components (PhysX has been torn down)
    for (UINT i = 0; i < m_vecPhysicsObj.size(); i++)
    {
        CharacterController* pCharacterController = m_vecPhysicsObj[i]->GetCharacterController();
        if (nullptr != pCharacterController)
            pCharacterController->m_runtimeShape = nullptr;

        Rigidbody* pRigidbody = m_vecPhysicsObj[i]->GetRigidbody();
        BoxCollider* pBoxCol = m_vecPhysicsObj[i]->GetBoxCollider();
        SphereCollider* pSphereCol = m_vecPhysicsObj[i]->GetSphereCollider();
        CapsuleCollider* pCapsuleCol = m_vecPhysicsObj[i]->GetCapsuleCollider();
        MeshCollider* pMeshCol = m_vecPhysicsObj[i]->GetMeshCollider();

        if (nullptr != pRigidbody)
            pRigidbody->m_runtimeBody = nullptr;
        if (nullptr != pBoxCol)
            pBoxCol->m_runtimeShape = nullptr;
        if (nullptr != pSphereCol)
            pSphereCol->m_runtimeShape = nullptr;
        if (nullptr != pCapsuleCol)
            pCapsuleCol->m_runtimeShape = nullptr;
        if (nullptr != pMeshCol)
            pMeshCol->m_runtimeShape = nullptr;
    }

    m_vecPhysicsObj.clear();
    m_listTrigger.clear();
}

RaycastHit PhysicsMgr::RayCast(Vec3 _Origin, Vec3 _Direction, float _Distance, WORD _LayerMask)
{
    RaycastHit Hit;
    Hit.Centroid = _Origin / m_pPM;
    Hit.Distance = 0.f;
    Hit.Normal = Vec3();
    Hit.Point = Vec3();
    Hit.pCollisionObj = nullptr;

    bool IsRunning = nullptr != m_scene;
    if (!IsRunning)
        OnPhysicsStart();

    PxQueryFilterData filterData = PxQueryFilterData();
    filterData.data.word0 = _LayerMask; // layers to query against

    PxRaycastBuffer HitResult;
    bool status = m_scene->raycast(Hit.Centroid, _Direction.Normalize(), _Distance / m_pPM, HitResult, PxHitFlag::eDEFAULT, filterData);
    if (status)
    {
        PxShape* shape = (PxShape*)HitResult.block.shape;

        Hit.Centroid *= m_pPM;
        Hit.Point = HitResult.block.position * m_pPM;
        Hit.Distance = (Hit.Point - Hit.Centroid).Length();
        Hit.Normal = HitResult.block.normal;
        Hit.pCollisionObj = ((Collider*)shape->userData)->GetOwner();
    }

    if (!IsRunning)
        OnPhysicsStop();

    return Hit;
}

RaycastHit PhysicsMgr::RayCast(Vec3 _Origin, Vec3 _Direction, float _Distance, const vector<wstring>& _LayerNames)
{
    WORD LayerMask = 0;

    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();

    for (const wstring& LayerName : _LayerNames)
    {
        Layer* pCurLayer = pCurLevel->GetLayer(LayerName);

        if (nullptr == pCurLayer)
            continue;

        int LayerIdx = pCurLayer->GetLayerIdx();
        LayerMask |= (1 << LayerIdx);
    }

    if (0 == LayerMask)
        return RaycastHit();

    return RayCast(_Origin, _Direction, _Distance, LayerMask);
}

void PhysicsMgr::AddPhysicsObject(GameObject* _GameObject)
{
    if (nullptr == m_scene || nullptr == _GameObject || !_GameObject->IsActive() || _GameObject->IsDead())
        return;

    Transform* pTr = _GameObject->GetTransform();

    Vec3 WorldPos = pTr->GetWorldPos();
    Quat WorldQuat = pTr->GetWorldQuaternion();
    Vec3 WorldScale = pTr->GetWorldScale();

    const float WorldRatio = pTr->GetWorldRatio();

    WorldPos /= m_pPM;
    WorldScale /= m_pPM;

    // PhysX rejects non-positive scale; bail out
    if (WorldScale.x <= 0.f || WorldScale.y <= 0.f || WorldScale.z <= 0.f)
        return;

    AddCharacterControllerObject(_GameObject);

    Rigidbody* pRigidbody = _GameObject->GetRigidbody();
    BoxCollider* pBoxCol = _GameObject->GetBoxCollider();
    SphereCollider* pSphereCol = _GameObject->GetSphereCollider();
    CapsuleCollider* pCapsuleCol = _GameObject->GetCapsuleCollider();
    MeshCollider* pMeshCol = _GameObject->GetMeshCollider();

    // no rigidbody/collider components present
    if (nullptr == pRigidbody && nullptr == pBoxCol && nullptr == pSphereCol && nullptr == pCapsuleCol && nullptr == pMeshCol)
    {
        // still register if a character controller alone exists
        CharacterController* pCharacterController = _GameObject->GetCharacterController();
        if (nullptr != pCharacterController)
        {
            m_vecPhysicsObj.push_back(_GameObject);
        }

        return;
    }

    // initial world pose for the new actor
    PxTransform PxTr = PxTransform(WorldPos.x, WorldPos.y, WorldPos.z, PxQuat(WorldQuat.x, WorldQuat.y, WorldQuat.z, WorldQuat.w));

    PxRigidActor* RigidActor = nullptr;

    if (nullptr != pRigidbody)
    {
        PxRigidDynamic* dynamicRigid = m_physics->createRigidDynamic(PxTr);

        dynamicRigid->setMass(pRigidbody->m_mass);
        dynamicRigid->setLinearDamping(pRigidbody->m_drag);
        dynamicRigid->setAngularDamping(pRigidbody->m_angularDrag);
        dynamicRigid->setActorFlag(PxActorFlag::eDISABLE_GRAVITY, !pRigidbody->m_bGravity);
        dynamicRigid->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, pRigidbody->m_bKinematic);

        switch (pRigidbody->m_collisionDetectionType)
        {
        case CollisionDetection_TYPE::Discrete: {
            dynamicRigid->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, false);
            dynamicRigid->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, false);
        }
        break;
        case CollisionDetection_TYPE::Continuous: {
            dynamicRigid->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);
            dynamicRigid->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, false);
        }
        break;
        case CollisionDetection_TYPE::ContinuousSpecutive: {
            dynamicRigid->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);
            dynamicRigid->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, true);
        }
        break;
        }

        dynamicRigid->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_X, pRigidbody->m_freezePosition[0]);
        dynamicRigid->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Y, pRigidbody->m_freezePosition[1]);
        dynamicRigid->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Z, pRigidbody->m_freezePosition[2]);
        dynamicRigid->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_X, pRigidbody->m_freezeRotation[0]);
        dynamicRigid->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y, pRigidbody->m_freezeRotation[1]);
        dynamicRigid->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z, pRigidbody->m_freezeRotation[2]);

        RigidActor = dynamicRigid;
        pRigidbody->m_runtimeBody = dynamicRigid;
    }
    // collider-only object becomes a static actor
    else
    {
        PxRigidStatic* staticRigid = m_physics->createRigidStatic(PxTr);
        RigidActor = staticRigid;
    }

    int LayerIdx = _GameObject->GetLayerIdx();
    PxFilterData filterData;
    filterData.word0 = (1 << LayerIdx);    // owner's layer bit
    filterData.word1 = m_matrix[LayerIdx]; // collision mask for this layer

    Ptr<PhysicMaterial> pDefaultMtrl = AssetMgr::GetInst()->FindAsset<PhysicMaterial>(L"Default Material");
    PxMaterial* DefaultPxMtrl =
        m_physics->createMaterial(pDefaultMtrl->GetStaticFriction(), pDefaultMtrl->GetDynamicFriction(), pDefaultMtrl->GetBounciness());

    // Box Collider
    if (nullptr != pBoxCol && pBoxCol->m_bEnabled)
    {
        PxMaterial* pPxMtrl = DefaultPxMtrl;
        if (nullptr != pBoxCol->m_mtrl)
        {
            pPxMtrl = m_physics->createMaterial(pBoxCol->m_mtrl->GetStaticFriction(), pBoxCol->m_mtrl->GetDynamicFriction(),
                                                pBoxCol->m_mtrl->GetBounciness());
        }

        PxShape* shape = PxRigidActorExt::createExclusiveShape(*RigidActor, PxBoxGeometry(WorldScale * pBoxCol->m_size), *pPxMtrl);

        shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, true);

        // trigger
        if (pBoxCol->m_bTrigger)
        {
            shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
            shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
        }

        // apply collider local offset
        PxTransform LocalPos = shape->getLocalPose();
        LocalPos.p = WorldRatio * pBoxCol->GetCenter();
        LocalPos.p /= m_pPM;
        shape->setLocalPose(LocalPos);

        shape->setSimulationFilterData(filterData);
        shape->setQueryFilterData(filterData);

        shape->userData = (void*)pBoxCol;
        pBoxCol->m_runtimeShape = shape;
    }

    // Sphere Collider
    if (nullptr != pSphereCol && pSphereCol->m_bEnabled)
    {
        PxMaterial* pPxMtrl = DefaultPxMtrl;
        if (nullptr != pSphereCol->m_mtrl)
        {
            pPxMtrl = m_physics->createMaterial(pSphereCol->m_mtrl->GetStaticFriction(), pSphereCol->m_mtrl->GetDynamicFriction(),
                                                pSphereCol->m_mtrl->GetBounciness());
        }

        PxShape* shape = PxRigidActorExt::createExclusiveShape(*RigidActor, PxSphereGeometry(WorldScale.x * pSphereCol->m_radius * 2.f), *pPxMtrl);

        shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, true);

        // trigger
        if (pSphereCol->IsTrigger())
        {
            shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
            shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
        }

        // apply collider local offset
        PxTransform LocalPos = shape->getLocalPose();
        LocalPos.p = WorldRatio * pSphereCol->GetCenter();
        LocalPos.p /= m_pPM;
        shape->setLocalPose(LocalPos);

        shape->setSimulationFilterData(filterData);
        shape->setQueryFilterData(filterData);

        shape->userData = (void*)pSphereCol;
        pSphereCol->m_runtimeShape = shape;
    }

    // Capsule Collider
    if (nullptr != pCapsuleCol && pCapsuleCol->m_bEnabled)
    {
        PxMaterial* pPxMtrl = DefaultPxMtrl;
        if (nullptr != pCapsuleCol->m_mtrl)
        {
            pPxMtrl = m_physics->createMaterial(pCapsuleCol->m_mtrl->GetStaticFriction(), pCapsuleCol->m_mtrl->GetDynamicFriction(),
                                                pCapsuleCol->m_mtrl->GetBounciness());
        }

        // align capsule to chosen axis
        PxQuat PxRelativeQuat = PxQuat(PxHalfPi, PxVec3(0, 0, 1));
        float RadiusScale = 1.f;
        float HeightScale = 1.f;

        switch (pCapsuleCol->m_direction)
        {
        case AXIS_TYPE::X: {
            PxRelativeQuat *= PxQuat(PxHalfPi, PxVec3(0, 0, 1));

            RadiusScale = WorldScale.y > WorldScale.z ? WorldScale.y : WorldScale.z;
            HeightScale = WorldScale.x;
        }
        break;
        case AXIS_TYPE::Y: {
            RadiusScale = WorldScale.x > WorldScale.z ? WorldScale.x : WorldScale.z;
            HeightScale = WorldScale.y;
        }
        break;
        case AXIS_TYPE::Z: {
            PxRelativeQuat = PxQuat(PxHalfPi, PxVec3(0, 1, 0));

            RadiusScale = WorldScale.x > WorldScale.y ? WorldScale.x : WorldScale.y;
            HeightScale = WorldScale.z;
        }
        break;
        }

        PxShape* shape = PxRigidActorExt::createExclusiveShape(
            *RigidActor, PxCapsuleGeometry(RadiusScale * pCapsuleCol->m_radius, HeightScale * (pCapsuleCol->m_height / 2.f - pCapsuleCol->m_radius)),
            *pPxMtrl);

        shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, true);

        // trigger
        if (pCapsuleCol->IsTrigger())
        {
            shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
            shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
        }

        // apply collider local offset
        PxTransform LocalPos = shape->getLocalPose();
        LocalPos.p = WorldRatio * pCapsuleCol->GetCenter();
        LocalPos.p /= m_pPM;
        LocalPos.q = LocalPos.q * PxRelativeQuat;
        shape->setLocalPose(LocalPos);

        shape->setSimulationFilterData(filterData);
        shape->setQueryFilterData(filterData);

        shape->userData = (void*)pCapsuleCol;
        pCapsuleCol->m_runtimeShape = shape;
    }

    // Mesh Collider
    if (nullptr != pMeshCol && nullptr != pMeshCol->GetMesh() && pMeshCol->m_bEnabled)
    {
        PxMaterial* pPxMtrl = DefaultPxMtrl;
        if (nullptr != pMeshCol->m_mtrl)
        {
            pPxMtrl = m_physics->createMaterial(pMeshCol->m_mtrl->GetStaticFriction(), pMeshCol->m_mtrl->GetDynamicFriction(),
                                                pMeshCol->m_mtrl->GetBounciness());
        }

        Ptr<Mesh> pMesh = pMeshCol->GetMesh();

        PxConvexMeshDesc convexDesc;
        convexDesc.points.count = pMesh->GetVtxCount();
        convexDesc.points.stride = sizeof(Vtx);
        convexDesc.points.data = pMesh->GetVtxSysMem();

        if (pMeshCol->m_bConvex)
            convexDesc.flags |= PxConvexFlag::eCOMPUTE_CONVEX;

        // cook convex mesh
        PxTolerancesScale scale;
        PxCookingParams params(scale);
        PxDefaultMemoryOutputStream buf;
        PxConvexMeshCookingResult::Enum result;

        // only create when cooking succeeds
        if (PxCookConvexMesh(params, convexDesc, buf, &result))
        {
            PxDefaultMemoryInputData input(buf.getData(), buf.getSize());
            PxConvexMesh* convexMesh = m_physics->createConvexMesh(input);

            PxShape* shape = PxRigidActorExt::createExclusiveShape(*RigidActor, PxConvexMeshGeometry(convexMesh, PxMeshScale(WorldScale)), *pPxMtrl);

            shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, true);

            // trigger
            if (pMeshCol->m_bTrigger)
            {
                shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
                shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
            }

            shape->setSimulationFilterData(filterData);
            shape->setQueryFilterData(filterData);

            shape->userData = (void*)pMeshCol;
            pMeshCol->m_runtimeShape = shape;
        }
    }

    // recompute inertia from configured mass
    if (nullptr != pRigidbody)
    {
        PxRigidBody* body = (PxRigidBody*)pRigidbody->m_runtimeBody;
        PxRigidBodyExt::updateMassAndInertia(*body, body->getMass());
    }

    RigidActor->userData = (void*)_GameObject;
    m_scene->addActor(*RigidActor);
    m_vecPhysicsObj.push_back(_GameObject);
}

void PhysicsMgr::AddCharacterControllerObject(GameObject* _GameObject)
{
    CharacterController* pCharacterController = _GameObject->GetCharacterController();

    if (nullptr == pCharacterController || !pCharacterController->m_bEnabled)
        return;

    Transform* pTr = _GameObject->GetTransform();

    Vec3 WorldScale = pTr->GetWorldScale();
    WorldScale /= m_pPM;

    Ptr<PhysicMaterial> pDefaultMtrl = AssetMgr::GetInst()->FindAsset<PhysicMaterial>(L"Default Material");
    PxMaterial* DefaultPxMtrl =
        m_physics->createMaterial(pDefaultMtrl->GetStaticFriction(), pDefaultMtrl->GetDynamicFriction(), pDefaultMtrl->GetBounciness());

    float RadiusScale = WorldScale.x > WorldScale.z ? WorldScale.x : WorldScale.z;
    float HeightScale = WorldScale.y;

    PxCapsuleControllerDesc desc;
    desc.slopeLimit = max(cosf(DirectX::XMConvertToRadians(pCharacterController->m_slopeLimit)), 0.f);
    desc.stepOffset = pCharacterController->m_stepOffset;
    desc.contactOffset = pCharacterController->m_skinWidth;
    desc.radius = pCharacterController->m_radius * RadiusScale;
    desc.height = (pCharacterController->m_height - (pCharacterController->m_radius * 2.f)) * HeightScale;
    desc.climbingMode = PxCapsuleClimbingMode::eCONSTRAINED;
    desc.material = DefaultPxMtrl;

    Vec3 WorldPos = pTr->GetWorldPos();
    WorldPos += pTr->GetWorldRatio() * pCharacterController->m_center;
    WorldPos /= m_pPM;
    desc.position = PxVec3d(WorldPos.x, WorldPos.y, WorldPos.z);

    desc.reportCallback = &m_controllerHitCallback;
    desc.userData = (void*)pCharacterController;

    if (desc.isValid())
    {
        int LayerIdx = _GameObject->GetLayerIdx();
        PxFilterData filterData;
        filterData.word0 = (1 << LayerIdx);    // owner's layer bit
        filterData.word1 = m_matrix[LayerIdx]; // collision mask for this layer

        PxController* PxCharacterController = m_controllerMgr->createController(desc);
        pCharacterController->m_runtimeShape = PxCharacterController;

        // tag controller-owned shapes for callbacks/queries
        PxRigidDynamic* PxActor = PxCharacterController->getActor();
        PxU32 nbShapes = PxActor->getNbShapes();
        std::vector<PxShape*> vecShapes(nbShapes);
        PxActor->getShapes(vecShapes.data(), nbShapes);

        for (UINT i = 0; i < vecShapes.size(); i++)
        {
            vecShapes[i]->userData = (void*)pCharacterController;

            vecShapes[i]->setSimulationFilterData(filterData);
            vecShapes[i]->setQueryFilterData(filterData);
        }
    }
}

void PhysicsMgr::RemovePhysicsObject(GameObject* _GameObject)
{
    if (nullptr == m_scene || nullptr == _GameObject)
        return;

    // LOG(Log, "RemovePhysicsObject : %s", ToString(_GameObject->GetName()).c_str());

    CharacterController* pCharacterController = _GameObject->GetCharacterController();
    if (nullptr != pCharacterController && nullptr != pCharacterController->m_runtimeShape)
    {
        ((PxController*)pCharacterController->m_runtimeShape)->release();
        pCharacterController->m_runtimeShape = nullptr;
    }

    for (UINT i = 0; i < m_vecPhysicsObj.size(); i++)
    {
        if (m_vecPhysicsObj[i] != _GameObject)
            continue;

        Rigidbody* pRigidbody = m_vecPhysicsObj[i]->GetRigidbody();
        BoxCollider* pBoxCol = m_vecPhysicsObj[i]->GetBoxCollider();
        SphereCollider* pSphereCol = m_vecPhysicsObj[i]->GetSphereCollider();
        CapsuleCollider* pCapsuleCol = m_vecPhysicsObj[i]->GetCapsuleCollider();
        MeshCollider* pMeshCol = m_vecPhysicsObj[i]->GetMeshCollider();

        PxRigidActor* RigidActor = nullptr;

        // resolve the actor from rigidbody or any collider
        if (nullptr != pRigidbody)
            RigidActor = (PxRigidActor*)pRigidbody->m_runtimeBody;
        else if (nullptr != pBoxCol && nullptr != pBoxCol->m_runtimeShape)
            RigidActor = ((PxShape*)pBoxCol->m_runtimeShape)->getActor();
        else if (nullptr != pSphereCol && nullptr != pSphereCol->m_runtimeShape)
            RigidActor = ((PxShape*)pSphereCol->m_runtimeShape)->getActor();
        else if (nullptr != pCapsuleCol && nullptr != pCapsuleCol->m_runtimeShape)
            RigidActor = ((PxShape*)pCapsuleCol->m_runtimeShape)->getActor();
        else if (nullptr != pMeshCol && nullptr != pMeshCol->m_runtimeShape)
            RigidActor = ((PxShape*)pMeshCol->m_runtimeShape)->getActor();

        if (nullptr != RigidActor)
        {
            m_scene->removeActor(*RigidActor);
        }

        m_vecPhysicsObj.erase(m_vecPhysicsObj.begin() + i);

        // drop any trigger pairs that reference this object's colliders
        std::list<std::pair<Collider*, Collider*>>::iterator iter = m_listTrigger.begin();
        while (iter != m_listTrigger.end())
        {
            if (iter->first == pCharacterController || iter->second == pCharacterController || iter->first == pBoxCol || iter->second == pBoxCol ||
                iter->first == pSphereCol || iter->second == pSphereCol || iter->first == pCapsuleCol || iter->second == pCapsuleCol ||
                iter->first == pMeshCol || iter->second == pMeshCol)
            {
                iter = m_listTrigger.erase(iter);
                continue;
            }

            ++iter;
        }

        if (nullptr != pRigidbody)
            pRigidbody->m_runtimeBody = nullptr;
        if (nullptr != pBoxCol)
            pBoxCol->m_runtimeShape = nullptr;
        if (nullptr != pSphereCol)
            pSphereCol->m_runtimeShape = nullptr;
        if (nullptr != pCapsuleCol)
            pCapsuleCol->m_runtimeShape = nullptr;
        if (nullptr != pMeshCol)
            pMeshCol->m_runtimeShape = nullptr;

        break;
    }
}

void PhysicsMgr::LayerCheck(UINT _LeftLayer, UINT _RightLayer, bool _bCheck)
{
    UINT iRow = (UINT)_LeftLayer;
    UINT iCol = (UINT)_RightLayer;

    if (_bCheck)
    {
        m_matrix[iRow] |= (1 << iCol);
        m_matrix[iCol] |= (1 << iRow);
    }
    else
    {
        m_matrix[iRow] &= ~(1 << iCol);
        m_matrix[iCol] &= ~(1 << iRow);
    }
}

void PhysicsMgr::LayerCheck(Level* _CurLevel, const wstring& _LeftLayer, const wstring& _RightLayer)
{
    Layer* pLeftLayer = _CurLevel->GetLayer(_LeftLayer);
    Layer* pRightLayer = _CurLevel->GetLayer(_RightLayer);

    // bail if either layer name is unknown
    if (nullptr == pLeftLayer || nullptr == pRightLayer)
    {
        assert(nullptr);
        return;
    }

    LayerCheck(pLeftLayer->GetLayerIdx(), pRightLayer->GetLayerIdx());
}

void PhysicsMgr::EnableAllLayer()
{
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        m_matrix[i] = 0xFFFF;
    }
}

void PhysicsMgr::DisableAllLayer()
{
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        m_matrix[i] = 0;
    }
}

} // namespace forest
