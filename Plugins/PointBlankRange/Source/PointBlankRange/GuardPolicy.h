#pragma once
#include "CoreMinimal.h"
#include "Misc/FileHelper.h"
#include <cstdlib>

// Inference only. The lab can reload a candidate, while every raid uses the
// same reviewed weights from plugin resources, independent of per-user saves.
template<int Inputs,int Hidden,int Outputs>
struct TGuardNetwork
{
    float Params[Inputs*Hidden+Hidden+Hidden*Hidden+Hidden+Hidden*Outputs+Outputs]={};

    bool LoadWeights(const FString& Path,const TCHAR* Version)
    {
        FString Raw;
        if (!FFileHelper::LoadFileToString(Raw,*Path)) return false;
        TArray<FString> Tokens;
        Raw.ParseIntoArrayWS(Tokens);
        if (Tokens.Num()!=UE_ARRAY_COUNT(Params)+1 || Tokens[0]!=Version) return false;
        int I=1;
        for (float& Value:Params)
        {
            char* End=nullptr;
            const FTCHARToUTF8 Token(*Tokens[I++]);
            Value=std::strtof(Token.Get(),&End);
            if (!End || *End || !FMath::IsFinite(Value) || FMath::Abs(Value)>100) return false;
        }
        return true;
    }

    void Predict(const float* Input,float* Q) const
    {
        const float* P=Params;
        auto Dense=[&](const float* X,int N,float* Y,int M,bool Rectify)
        {
            for (int J=0;J<M;++J)
            {
                float Sum=P[N*M+J];
                for (int I=0;I<N;++I) Sum+=X[I]*P[I*M+J];
                Y[J]=Rectify?FMath::Max(0.f,Sum):Sum;
            }
            P+=N*M+M;
        };
        float A[Hidden],B[Hidden];
        Dense(Input,Inputs,A,Hidden,true);
        Dense(A,Hidden,B,Hidden,true);
        Dense(B,Hidden,Q,Outputs,false);
    }
};

struct FGuardSearchPolicy : TGuardNetwork<12,32,6>
{
    int Select(const float* X,uint8 Mask,float* Q) const
    {
        Predict(X,Q);
        int Best=INDEX_NONE;
        for (int I=0;I<6;++I)
            if ((Mask & (1<<I)) && FMath::IsFinite(Q[I]) && (Best<0 || Q[I]>Q[Best])) Best=I;
        return Best;
    }
};

struct FGuardPolicy : TGuardNetwork<11,16,2>
{
    bool LoadPolicy(const FString& Path) { return LoadWeights(Path,TEXT("NS11B2")); }
};
