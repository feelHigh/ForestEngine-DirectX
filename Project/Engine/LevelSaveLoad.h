#pragma once


namespace forest
{
class Level;
class Layer;
class GameObject;

class LevelSaveLoad
{
public:
    static void SaveLevel(Level* _Level, const wstring& _LevelFileName);
    static void SaveLayer(Layer* _Layer, FILE* _File);
    static void SaveGameObject(GameObject* _Obj, FILE* _File);

    static Level* LoadLevel(const wstring& _LevelFileName);
    static void LoadLayer(Layer* _Layer, FILE* _File);
    static GameObject* LoadGameObject(GameObject* _ParentObj, FILE* _File);

public:
    static const wstring& GetLevelExtension() { return Level_extension; }

private:
    static void PaddingMemoryBlock(UINT MemoryByte, FILE* _File, bool _bRead);

private:
    static wstring Level_extension;
    const static UINT MemoryBlockSize;
};

} // namespace forest
