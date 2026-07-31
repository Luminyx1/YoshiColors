#define TELKIN_REGISTERS
#include <telkin/Telkin.h>
#include <prim/seadSafeString.h>
#include <effect/EffectID.h>

void main() { } // don't care :)

namespace yc {

sead::SafeString yoshiTexArray[] = {
    "Yoshi_TexGreen",
    "Yoshi_TexLightBlue",
    "Yoshi_TexPink",
    "Yoshi_TexYellow",
};

f32 yoshiTexFrame[] = {
    0.0f,
    1.0f,
    2.0f,
    3.0f,
};

EffectID yoshiTexEffect[] = {
    RP_EggY_green,
    RP_EggY_red,
    RP_EggY_yellow,
    RP_EggY_blue,
};

u32 yoshiTexNum = sizeof(yoshiTexArray) / sizeof(sead::SafeString); //! If this changes you also need to patch u32_ARRAY_1015f5E4 to be longer

// TODO: Just nop the u32_ARRAY_1015f5E4 lookup? It's kinda useless it just scrambles the array order above

}

// Redirect the YoshiModel constructor to use a custom array instead of the default one which has 4 greens
namespace yc {
    void redirectToCustomTexArray() tAssembly(
        // r4 = &yoshiTexArray + (r30 * 8)
        lis      r4, _ZN2yc13yoshiTexArrayE@ha;
        addi     r4, r4, _ZN2yc13yoshiTexArrayE@l;
        mr       r3, r30;
        mulli    r3, r3, 8;
        add      r4, r4, r3;
        mr       r3, r31;
        blr;
    )
}
tBranch(0x02967AE8, yc::redirectToCustomTexArray, tk::BranchType::bl); // YoshiModel::YoshiModel

// Randomize color in the egg (it also gets forwarded to the Yoshi)
namespace yc {
    void randomizeColor() tAssembly(
        tSaveVolatileRegisters;
        
        // sead::Random::getU32(sead::GlobalRandom::sInstance)
        lis      r3, _ZN4sead12GlobalRandom9sInstanceE@ha;
        lwz      r3, _ZN4sead12GlobalRandom9sInstanceE@l(r3);
        bl       _ZN4sead6Random6getU32Ev;

        lis      r4, _ZN2yc11yoshiTexNumE@ha;
        lwz      r4, _ZN2yc11yoshiTexNumE@l(r4);
        mulhwu   r4, r3, r4; // evil modulo hacking. x*n / 2^32
        
        // this->mColor = r4;
        stw      r4, 0x17F8(r31);
        
        tRestoreVolatileRegisters;
        blr;
    )
}
tBranch(0x028C51F0, yc::randomizeColor, tk::BranchType::bl); // YoshiEgg::create

// Set egg texture frame by color
namespace yc {
    void setEggFrame() tAssembly(
        // r3 = this->mColor;
        lwz     r3, 0x17F8(r31);
        
        // f0 = yc::yoshiTexFrame[r3];
        slwi    r3, r3, 2; // r3 *= sizeof(f32);
        lis     r4, _ZN2yc13yoshiTexFrameE@ha;
        addi    r4, r4, _ZN2yc13yoshiTexFrameE@l;
        add     r4, r4, r3;
        lfs     f0, 0x0(r4);
        
        // set the frame
        stfs    f0, 0x10(r12);
        
        blr;
    )
}
tBranch(0x028C4EEC, yc::setEggFrame, tk::BranchType::bl); // YoshiEgg::loadActorRes

// Set egg break particle by color
namespace yc {
    void setEggParticle() tAssembly(
        // r3 = this->mColor;
        lwz     r3, 0x17F8(r3);
        
        // r3 = yc::yoshiTexEffect[r3];
        slwi    r3, r3, 2; // r3 *= sizeof(EffectID);
        lis     r7, _ZN2yc14yoshiTexEffectE@ha;
        addi    r7, r7, _ZN2yc14yoshiTexEffectE@l;
        add     r7, r7, r3;
        lwz     r3, 0x0(r7);
        
        blr;
    )
}
tBranch(0x028C5578, yc::setEggParticle, tk::BranchType::bl); // YoshiEgg::spawnBreakEffect
