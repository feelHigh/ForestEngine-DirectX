#pragma once


namespace forest
{
template <typename T>
class Singleton
{
private:
    static T* m_this;

public:
    static T* GetInst()
    {
        if (nullptr == m_this)
        {
            m_this = new T;
        }

        return m_this;
    }

    static void Destroy()
    {
        if (nullptr != m_this)
        {
            delete m_this;
            m_this = nullptr;
        }
    }

public:
    Singleton()
    {
        // register Destroy() to run at program exit
        typedef void (*FUNC_TYPE)(void);
        atexit((FUNC_TYPE)(&Singleton::Destroy));
    }

    ~Singleton() {}
};

template <typename T>
T* Singleton<T>::m_this = nullptr;
} // namespace forest
