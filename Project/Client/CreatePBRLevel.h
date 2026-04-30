#pragma once


namespace forest
{
class Level;

class CreatePBRLevel
{
public:
    static Level* Create();

private:
    static void AddSample(Level* _CurLevel);
    static void AddModels(Level* _CurLevel);
};

} // namespace forest
