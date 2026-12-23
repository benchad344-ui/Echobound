/* Pofi: Minish Cap'e eklenen oynanabilir özgün karakter ve mekanikleri.
 * L            yerde zıpla, havada tekrar bas: süzül (en çok 4 kez)
 * SELECT tut   önündeki düşmanları içine çek, yutunca gücünü al
 * SELECT bas   alınan gücü kullan
 * L+SELECT     Ezlo ipucu (oyunun asıl SELECT işlevi) */
#include "global.h"
#include "entity.h"
#include "player.h"
#include "playeritem.h"
#include "enemy.h"
#include "main.h"
#include "common.h"
#include "sound.h"
#include "message.h"
#include "room.h"
#include "ui.h"
#include "vram.h"
#include "asm.h"
#include "physics.h"
#include "effects.h"
#include "object.h"
#include "pauseMenu.h"

extern const u32 pofi_img[][128];
extern u8 orig_DoPlayerAction[];
extern void sub_08077F84(void);
extern void GenerateAreaHint(void);
extern void ForceSetPlayerState(u32);
extern void SetPlayerEventPriority(void);

enum { PWR_NONE, PWR_FIRE, PWR_SWORD, PWR_BOMB, PWR_STAR };
enum { MAX_FLAPS = 4, MAX_HEIGHT = 40, HOLD = 9, REACH = 72, EAT = 20, FIRE_MARK = 0x5F };

typedef struct {
    Entity ghost;              /* çizim listesine verilen kopya */
    u8 power, shots, flaps, hold;
    u8 inhaling, facing, cooldown, slot;
    u8 step, puff, happy, used;
} Pofi;
#define P (*(Pofi*)0x0203F000)  /* oyunun kullanmadığı EWRAM; menü açılışta sıfırlar */
#define pl gPlayerEntity.base
#define st gPlayerState

static u32 power_of(u32 id) {   /* yalnızca sıradan düşmanlar; diğerleri yutulamaz */
    switch (id) {
        case WIZZROBE_FIRE: case FIREBALL_GUY: case MINI_FIREBALL_GUY: case HELMASAUR: case KEESE:
            return PWR_FIRE;
        case STALFOS: case SPEAR_MOBLIN: case BOW_MOBLIN: case ACRO_BANDIT: case MULLDOZER: case GOBDO:
            return PWR_SWORD;
        case BOBOMB: case BOMB_PEAHAT: case ROCK_CHUCHU: case SPIKED_BEETLE:
            return PWR_BOMB;
        case OCTOROK: case CHUCHU: case LEEVER: case PEAHAT: case SPINY_CHUCHU: case PUFFSTOOL: case SLUGGULA:
        case TEKTITE: case WIZZROBE_WIND: case WIZZROBE_ICE: case ROPE: case SMALL_PESTO: case CROW:
        case CLOUD_PIRANHA: case GHINI: case SLIME: case MINI_SLIME: case BEETLE:
            return PWR_STAR;
    }
    return PWR_NONE;
}

static u32 can_act(void) {
    return pl.action == PLAYER_NORMAL && st.controlMode == CONTROL_ENABLED && !(gMessage.state & 0x7f) &&
           !st.swim_state && !st.heldObject && !st.attack_status && !st.sword_state && !st.gustJarState &&
           !st.moleMittsState && !st.mobility && !st.killed && st.item == NULL && pl.knockbackDuration == 0 &&
           !gPauseMenuOptions.disabled && gHUD.hideFlags == HUD_HIDE_NONE &&
           !(st.flags & (PL_BUSY | PL_DROWNING | PL_CAPTURED | PL_USE_PORTAL | PL_HIDDEN | PL_MINISH | PL_DISABLE_ITEMS |
                         PL_FALLING | PL_FROZEN | PL_IN_MINECART | PL_ROLLING | PL_MOLDWORM_CAPTURED | PL_IN_HOLE |
                         PL_CLONING | PL_PARACHUTE | PL_ENTER_MINECART | PL_CLIMBING));
}

static void jump(void) {
    if (st.jump_status == 0 && pl.z.WORD == 0) {
        InteractableObject* o = gPossibleInteraction.currentObject;
        if (st.floor_type == SURFACE_DOOR || st.floor_type == SURFACE_DOOR_13 || st.floor_type == SURFACE_PIT)
            return;
        if (o != NULL && gPossibleInteraction.currentIndex != 0xff && (u8)(o->kinstoneId - 1) < 100)
            return;                                     /* L burada kinstone birleştirir */
        P.flaps = 0;
        pl.zVelocity = Q_16_16(2.0);
        st.jump_status = 1;
        sub_08077F84();
        SoundReq(SFX_PLY_JUMP);
    } else if ((st.jump_status & 7) == 2 && !(st.jump_status & 0xE8) && P.flaps < MAX_FLAPS) {
        P.flaps++;
        P.puff = 1;
        pl.zVelocity = pl.z.HALF.HI > -MAX_HEIGHT ? Q_16_16(1.25) : Q_16_16(0.25);
        st.jump_status |= 0x10;                         /* yarım yerçekimi */
        SoundReq(SFX_172);
    }
}

static void use_power(void) {
    static const s8 off[] = { 0, -10, 10, 0, 0, 8, -10, 0 };
    const s8* o = &off[pl.animationState & 6];
    Entity* e;
    if (P.power == PWR_NONE || P.cooldown)
        return;
    if (P.power == PWR_BOMB) {
        if (st.jump_status) return;
        e = CreatePlayerItem(PLAYER_ITEM_BOMB, 0xff, 0, 7);
        if (e == NULL) return;
        e->x.WORD = pl.x.WORD + (o[0] << 16);
        e->y.WORD = pl.y.WORD + (o[1] << 16);
        P.cooldown = 70;
        SoundReq(SFX_PLACE_OBJ);
    } else if (P.power == PWR_FIRE) {
        Entity* flame;
        /* oyundaki "ateş çubuğu" mermisi aslında bir ışın: görünmez taşıyıcı yapılır, üstüne alev biner */
        e = CreatePlayerItem(PLAYER_ITEM_FIRE_ROD_PROJECTILE, 0, 0, FIRE_MARK);
        if (e == NULL) return;
        CopyPosition(&pl, e);
        e->parent = &pl;
        e->animationState = pl.animationState & 6;
        flame = CreateObject(FLAME, 3, 60);
        if (flame != NULL) {
            flame->parent = e;
            CopyPosition(e, flame);
        }
        P.cooldown = 30;
    } else {
        e = CreatePlayerItem(PLAYER_ITEM_SWORD_BEAM1, 0, 0, 0);
        if (e == NULL) return;
        e->parent = &pl;
        P.cooldown = 24;
    }
    if (P.shots && --P.shots == 0)
        P.power = PWR_NONE;
}

static void inhale(void) {
    LinkedList* l;
    s32 a = P.facing & 6;
    for (l = gEntityLists; l < gEntityLists + 9; l++) {
        Entity *e, *next;
        for (e = l->first; (LinkedList*)e != l; e = next) {
            s32 dx, dy, f, s;
            u32 pw;
            next = e->next;
            if (e->kind != ENEMY || !(pw = power_of(e->id)) || !(e->flags & ENT_DID_INIT) || !e->health ||
                !e->action || !(e->flags & ENT_COLLIDE) || !e->spriteSettings.draw || (e->gustJarState & 4) ||
                !(e->collisionLayer & pl.collisionLayer))
                continue;
            dx = e->x.HALF.HI - pl.x.HALF.HI;
            dy = e->y.HALF.HI - pl.y.HALF.HI;
            f = a == 0 ? -dy : a == 2 ? dx : a == 4 ? dy : -dx;
            s = (a & 2) ? dy : dx;
            if (s < 0) s = -s;
            if (f < -4 || f > REACH || s > 14 + f / 3)
                continue;
            if (f < EAT && s < 16) {
                /* rüzgâr kavanozuyla aynı ölüm yolu: eşya düşürür, oda sayaçları doğru kalır */
                e->health = 0;
                e->knockbackDuration = 0;
                e->contactFlags = 0x13;
                e->gustJarFlags = (e->gustJarFlags & 0xf0) | 1;
                e->flags &= ~ENT_COLLIDE;
                P.power = pw;
                P.shots = pw == PWR_STAR ? 3 : 0;
                P.happy = 40;
                P.inhaling = 0;
                P.used = 1;
                SoundReq(SFX_HEART_GET);
                return;
            } else {
                s32 vx = dx > 1 ? -0x18000 : dx < -1 ? 0x18000 : 0, vy = dy > 1 ? -0x18000 : dy < -1 ? 0x18000 : 0;
                if (GetCollisionDataAtWorldCoords((e->x.WORD + vx) >> 16, (e->y.WORD + vy) >> 16, e->collisionLayer) == 0) {
                    e->x.WORD += vx;
                    e->y.WORD += vy;
                }
            }
        }
    }
}

void pofi_action(PlayerEntity* this) {
    void (*const* table)(PlayerEntity*) = *(void (*const**)(PlayerEntity*))orig_DoPlayerAction;
    u32 ok = can_act(), sel = gInput.heldKeys & SELECT_BUTTON;

    if (P.cooldown) P.cooldown--;
    if (P.happy) P.happy--;
    if (st.jump_status == 0) P.puff = 0;

    if (ok && (gInput.newKeys & L_BUTTON) && !sel && !P.inhaling)
        jump();

    if (!ok || (gInput.heldKeys & L_BUTTON)) {
        P.hold = 0; P.inhaling = 0; P.used = 1;
    } else if (sel) {
        if (!P.used) {
            if (P.hold < HOLD) P.hold++;
            else if (st.jump_status == 0) {
                if (!P.inhaling) { P.inhaling = 1; P.facing = pl.animationState; }
                if ((gRoomTransition.frameCount & 15) == 0) SoundReq(SFX_172);
                inhale();
            }
        }
    } else {
        if (P.hold && !P.inhaling && !P.used) use_power();
        P.hold = 0; P.inhaling = 0; P.used = 0;
    }

    table[pl.action](this);
    if (P.inhaling) pl.animationState = P.facing;
}

/* Pofi'nin ateşi: ışın görüntüsünü gizle (hasar taşıyıcıdan gelir) */
void pofi_fire(Entity* e) {
    if (e->kind == PLAYER_ITEM && *((u8*)e + 0x68) == FIRE_MARK)
        e->spriteSettings.draw = 0;
}

/* Boş bir VRAM yuvasını tutar (0: yer yok) */
static u32 claim_slot(void) {
    GfxSlot* s = &gGFXSlots.slots[P.slot];
    u32 i;
    if (P.slot && s->status == GFX_SLOT_PALETTE && s->gfxIndex == 0x7fff)
        return P.slot;
    for (i = MAX_GFX_SLOTS - 1; i >= 4; i--) {
        s = &gGFXSlots.slots[i];
        if (s->status == GFX_SLOT_FREE || s->status == GFX_SLOT_UNLOADED) {
            s->status = GFX_SLOT_PALETTE;
            s->vramStatus = 0;
            s->slotCount = 1;
            s->referenceCount = 0x80;
            s->unk_3 = 0;
            s->gfxIndex = 0x7fff;
            s->paletteIndex = 0;
            return P.slot = i;
        }
    }
    return P.slot = 0;
}

Entity* pofi_draw(Entity* e) {
    static const u8 pals[] = { 1, 0, 2, 4, 1 };
    Entity* g = &P.ghost;
    const u32* src;
    volatile u32* dst;
    u32 slot, i, f, a = e->animationState & 6;

    if (e->spriteSettings.draw == 0 || (slot = claim_slot()) == 0)
        return e;
    if (st.flags & PL_MINISH || e->action == PLAYER_FALL || e->action == PLAYER_INHOLE)
        f = 14;
    else if (e->action == PLAYER_SLEEP) f = 13;
    else if (e->action == PLAYER_ITEMGET || (P.happy && !st.jump_status && a == 4)) f = 12;
    else {
        if (st.framestate != PL_STATE_IDLE || st.direction != DIR_NONE) P.step++; else P.step = 0;
        f = (a == 4 ? 0 : a == 0 ? 8 : 4) + (P.inhaling ? 3 : P.puff ? 2 : (P.step >> 3) & 1);
    }
    for (i = 0; i < sizeof(Entity) / 4; i++) ((u32*)g)[i] = ((u32*)e)[i];
    g->spriteIndex = 3;                 /* tek 32x32 parçadan oluşan hazır kare */
    g->frameIndex = 203;
    g->spriteAnimation[2] = 0;          /* Link'in çok parçalı çizimini kapat */
    g->frameSpriteSettings = 0;
    g->spriteSettings.flipX = (f >= 4 && f < 8 && a == 2);
    g->spriteSettings.flipY = 0;
    g->spriteOffsetX = 0;
    g->spriteVramOffset = slot * 16 + 0x140;
    g->palette.raw = pals[P.power] * 0x11;
    src = pofi_img[f];
    dst = (volatile u32*)(0x06010000 + g->spriteVramOffset * 32);
    for (i = 0; i < 128; i++) dst[i] = src[i];
    return g;
}

u32 pofi_ezlo(void) {
    if ((gInput.heldKeys & (SELECT_BUTTON | L_BUTTON)) != (SELECT_BUTTON | L_BUTTON) ||
        st.controlMode != CONTROL_ENABLED || gPauseMenuOptions.disabled || gHUD.hideFlags != HUD_HIDE_NONE ||
        (st.flags & (PL_NO_CAP | PL_CAPTURED | PL_DISABLE_ITEMS)) || st.framestate_last > PL_STATE_WALK || st.item ||
        gPlayerEntity.unk_7a || ((pl.z.HALF.HI & 0x8000) && !st.field_0xa))
        return 0;
    GenerateAreaHint();
    ForceSetPlayerState(PL_STATE_TALKEZLO);
    SetPlayerEventPriority();
    return 1;
}
