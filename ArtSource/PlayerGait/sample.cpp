#include <fbxsdk.h>
#include <cstdio>

// Standalone offline tool. Write only numeric marker rows to stdout.
int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    auto manager = FbxManager::Create();
    manager->SetIOSettings(FbxIOSettings::Create(manager, IOSROOT));
    auto scene = FbxScene::Create(manager, "");
    auto importer = FbxImporter::Create(manager, "");
    if (!importer->Initialize(argv[1], -1, manager->GetIOSettings()) || !importer->Import(scene))
    {
        fprintf(stderr, "%s\n", importer->GetStatus().GetErrorString());
        manager->Destroy();
        return 1;
    }
    FbxSystemUnit::cm.ConvertScene(scene);
    FbxAxisSystem::MayaZUp.ConvertScene(scene);
    auto stack = scene->GetCurrentAnimationStack();
    if (!stack) return 2;
    auto span = stack->GetLocalTimeSpan();
    for (int frame = 0; frame <= int(span.GetDuration().GetSecondDouble() * 30 + .5); ++frame)
    {
        FbxTime time;
        time.SetSecondDouble(span.GetStart().GetSecondDouble() + frame / 30.);
        printf("%d", frame);
        for (auto name : {"Pelvis", "L_Thigh", "L_Shin", "L_Ankle", "L_Toes",
                          "R_Thigh", "R_Shin", "R_Ankle", "R_Toes"})
        {
            auto node = scene->FindNodeByName(name);
            if (!node) return 3;
            auto p = node->EvaluateGlobalTransform(time).GetT();
            printf(" %.4f %.4f %.4f", p[0], p[1], p[2]);
        }
        puts("");
    }
    manager->Destroy();
}
