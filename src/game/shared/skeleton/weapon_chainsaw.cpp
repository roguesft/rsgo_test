/*
 * Copyright (2026) Rogue <roguesft@proton.me>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 *
 *
*/

#include "cbase.h"
#include "basecombatweapon_shared.h"
#ifdef GAME_DLL
#include "player.h"
#else
#define CWeaponChainsaw c_WeaponChainsaw
#endif

class CWeaponChainsaw : public CBaseCombatWeapon
{
    DECLARE_CLASS(CWeaponChainsaw, CBaseCombatWeapon);
    DECLARE_NETWORKCLASS();
    DECLARE_PREDICTABLE();

public:
    CWeaponChainsaw();

    void PrimaryAttack();
    void ItemPostFrame();

    float GetRange() const { return 65.0f; }
    float GetDamage() const { return 20.0f; }

#ifndef CLIENT_DLL
    void Precache();
#endif
};

IMPLEMENT_NETWORKCLASS_ALIASED(WeaponChainsaw, DT_WeaponChainsaw)

BEGIN_NETWORK_TABLE(CWeaponChainsaw, DT_WeaponChainsaw)
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA(CWeaponChainsaw)
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS(weapon_chainsaw, CWeaponChainsaw);
PRECACHE_WEAPON_REGISTER(weapon_chainsaw);

CWeaponChainsaw::CWeaponChainsaw()
{
}

#ifndef CLIENT_DLL
void CWeaponChainsaw::Precache()
{
    BaseClass::Precache();

    PrecacheModel("models/weapons/v_chainsaw.mdl");
    PrecacheModel("models/weapons/w_chainsaw.mdl");

    PrecacheScriptSound("Chainsaw.Attack");
}
#endif

void CWeaponChainsaw::PrimaryAttack()
{
    CBasePlayer *pPlayer = ToBasePlayer(GetOwner());

    if (!pPlayer)
        return;

    if (gpGlobals->curtime < m_flNextPrimaryAttack)
        return;

#ifdef GAME_DLL

    Vector vecSrc = pPlayer->Weapon_ShootPosition();

    Vector vecForward;
    pPlayer->EyeVectors(&vecForward);

    Vector vecEnd = vecSrc + vecForward * GetRange();

    trace_t tr;

    UTIL_TraceLine(vecSrc, vecEnd, MASK_SHOT, pPlayer, COLLISION_GROUP_NONE, &tr);

    if (tr.DidHit() && tr.m_pEnt)
    {
        CTakeDamageInfo info(this, pPlayer, GetDamage(), DMG_SLASH);

        info.SetDamagePosition(tr.endpos);
        info.SetDamageForce(vecForward * 500.0f);

        tr.m_pEnt->TakeDamage(info);
    }

#endif

    SendWeaponAnim(ACT_VM_HITCENTER);

    EmitSound("Chainsaw.Attack");

    m_flNextPrimaryAttack = gpGlobals->curtime + 0.15f;
    m_flNextSecondaryAttack = gpGlobals->curtime + 0.15f;
}

void CWeaponChainsaw::ItemPostFrame()
{
    BaseClass::ItemPostFrame();
}
