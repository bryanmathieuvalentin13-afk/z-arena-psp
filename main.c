============================================================
// Z-ARENA 3D - Version PSP pour R40S (BOYHOM R40S / ArkOS)
// Portage du jeu HTML Z-Arena 3D - Meme jeu, memes 20 persos
// Optimise pour R40S : 480x272 interne, 30 FPS, peu de particules
// Controles PSP / R40S :
//  Stick analogique = bouger / voler
//  X = Attaque legere | Carre = Attaque lourde
//  Rond = Tir Ki / Kamehameha (si Ki >= 300)
//  Triangle = Transformation (si dispo) / Spark si Ki max
//  L = Dash | R = Garde / Charge Ki
//  Start = Pause | Select = Retour menu
// ============================================================
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspdebug.h>
#include <psprtc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "characters.h"

PSP_MODULE_INFO("Z-Arena 3D", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1024);

#define SCREEN_W 480
#define SCREEN_H 272
#define ARENA_R 18.0f
#define MAX_BLASTS 16
#define MAX_PARTICLES 48

// ---------- Utils ----------
static float clampf(float v, float a, float b){ return v<a?a:(v>b?b:v); }
static float dist2(float x1,float z1,float x2,float z2){ float dx=x2-x1, dz=z2-z1; return sqrtf(dx*dx+dz*dz); }
static unsigned int rgb(unsigned int c){ return 0xFF000000 | ((c&0xFF)<<16) | (c&0xFF00) | ((c>>16)&0xFF); } // 0xRRGGBB -> ABGR PSP

// ---------- Etats ----------
typedef enum { ST_TITLE, ST_SEL_P, ST_SEL_E, ST_FIGHT, ST_END } GameState;
static GameState state = ST_TITLE;
static int selP = 0, selE = 1;
static int winner = 0; // 0 = joueur, 1 = ennemi
static int timer = 99;
static int frame = 0;
static int paused = 0;

// ---------- Combattant en jeu ----------
typedef struct {
    int defIdx;
    float x, z, y; // y = hauteur vol
    float yaw; // orientation
    float hp; // 0-100
    float ki; // 0-700 (7 barres de 100)
    float spark; // 0-100
    int dashCd, atkCd, hitCd, guard;
    int combo;
    float vx, vz;
    int alive;
} Fighter;

static Fighter P, E;

typedef struct { int active; float x,y,z,vx,vy,vz; int owner; int dmg; int life; unsigned int color; int isUlt; } Blast;
static Blast blasts[MAX_BLASTS];

typedef struct { int active; float x,y,z,vx,vy,vz; int life; unsigned int color; } Particle;
static Particle parts[MAX_PARTICLES];

// ---------- Callbacks / GU ----------
static int exitCallback(int arg1, int arg2, void *common){ sceKernelExitGame(); return 0; }
static int callbackThread(SceSize args, void *argp){ int cbid = sceKernelCreateCallback("Exit", exitCallback, NULL); sceKernelRegisterExitCallback(cbid); sceKernelSleepThreadCB(); return 0; }
static int setupCallbacks(void){ int thid = sceKernelCreateThread("update_thread", callbackThread, 0x11, 0xFA0, 0, 0); if(thid>=0) sceKernelStartThread(thid,0,0); return thid; }

static unsigned int __attribute__((aligned(16))) list[262144];
static void initGu(void){
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, 512);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, (void*)0x88000, 512);
    sceGuDepthBuffer((void*)0x110000, 512);
    sceGuOffset(2048 - (SCREEN_W/2), 2048 - (SCREEN_H/2));
    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0,0,SCREEN_W,SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuFrontFace(GU_CW);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_CULL_FACE);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuFinish();
    sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

// ---------- Dessin 3D simple : boites comme dans le HTML ----------
typedef struct { float x,y,z; unsigned int color; } Vtx;
static void drawBox(float cx, float cy, float cz, float sx, float sy, float sz, unsigned int col){
    // 1 cube = 12 triangles via GU, ultra leger pour R40S
    ScePspFVector3 pos = {cx,cy,cz};
    sceGumPushMatrix();
    sceGumTranslate(&pos);
    sceGumScale(&(ScePspFVector3){sx,sy,sz});
    // On dessine un cube colore uni (pas de texture, comme le style HTML)
    // Utilise GU primitives : on passe par un tableau de sommets
    Vtx v[36];
    // On genere les 36 sommets d'un cube unitaire centre
    float s=0.5f;
    float pts[8][3] = {{-s,-s,-s},{s,-s,-s},{s,s,-s},{-s,s,-s},{-s,-s,s},{s,-s,s},{s,s,s},{-s,s,s}};
    int idx[36] = {0,1,2, 0,2,3, 4,6,5, 4,7,6, 0,4,5, 0,5,1, 1,5,6, 1,6,2, 2,6,7, 2,7,3, 3,7,4, 3,4,0};
    for(int i=0;i<36;i++){ v[i].x=pts[idx[i]][0]; v[i].y=pts[idx[i]][1]; v[i].z=pts[idx[i]][2]; v[i].color=col; }
    sceGuColor(col);
    sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D, 36, 0, v);
    sceGumPopMatrix();
}

static void drawCharacter(Fighter *f){
    const FighterDef *d = &FIGHTERS[f->defIdx];
    float h = d->height;
    float baseY = 0.5f + f->y;
    unsigned int auraCol = rgb(d->aura);
    unsigned int bodyCol = rgb(d->body1);
    unsigned int bodyCol2 = rgb(d->body2);
    // Aura : boite transparente autour si Ki haut ou Spark
    if(f->spark>0 || f->ki>300){
        drawBox(f->x, baseY+h*0.5f, f->z, 1.3f, h*1.4f, 1.3f, (auraCol & 0x55FFFFFF));
    }
    // Corps (torse)
    drawBox(f->x, baseY+h*0.55f, f->z, 0.7f, h*0.55f, 0.45f, bodyCol);
    // Jambes
    drawBox(f->x-0.18f, baseY+h*0.18f, f->z, 0.28f, h*0.35f, 0.3f, bodyCol2);
    drawBox(f->x+0.18f, baseY+h*0.18f, f->z, 0.28f, h*0.35f, 0.3f, bodyCol2);
    // Tete
    drawBox(f->x, baseY+h*0.95f, f->z, 0.45f, 0.4f, 0.45f, 0xFFDDBBAA);
    // Cheveux / aura tete
    drawBox(f->x, baseY+h*1.18f, f->z, 0.5f, 0.3f, 0.5f, rgb(d->ki1));
    // Bras - en garde ou en attaque
    float armF = (f->atkCd>0)? 0.6f:0.25f;
    drawBox(f->x-0.5f, baseY+h*0.6f, f->z+armF, 0.22f, 0.6f, 0.22f, bodyCol);
    drawBox(f->x+0.5f, baseY+h*0.6f, f->z+armF, 0.22f, 0.6f, 0.22f, bodyCol);
}

static void drawArena(void){
    // Sol arene - grand carre, comme dans le HTML
    for(int i=-9;i<9;i++) for(int j=-9;j<9;j++){
        unsigned int col = ((i+j)&1)? 0xFF1A2A6C : 0xFF0B1020;
        if(dist2(i*2, j*2, 0, 0) < ARENA_R) drawBox(i*2, -0.1f, j*2, 1.9f, 0.2f, 1.9f, col);
    }
    // Bordure ring
    for(int a=0;a<32;a++){ float ang=a*3.14159f*2/32; drawBox(cosf(ang)*ARENA_R, 0.3f, sinf(ang)*ARENA_R, 1.0f, 0.6f, 1.0f, 0xFFFF9500); }
    // Montagnes decor lointaines (tres leger)
    drawBox(-22, 2, -18, 6, 4, 4, 0xFF2A4A2A);
    drawBox(20, 3, -16, 7, 6, 5, 0xFF3A3A5A);
    drawBox(0, 1.5f, -24, 10, 3, 3, 0xFF1A1A3A);
}

static void drawBlastsAndParticles(void){
    for(int i=0;i<MAX_BLASTS;i++) if(blasts[i].active){
        drawBox(blasts[i].x, blasts[i].y, blasts[i].z, blasts[i].isUlt?1.2f:0.5f, blasts[i].isUlt?1.2f:0.5f, blasts[i].isUlt?1.2f:0.5f, blasts[i].color);
    }
    for(int i=0;i<MAX_PARTICLES;i++) if(parts[i].active){
        drawBox(parts[i].x, parts[i].y, parts[i].z, 0.25f,0.25f,0.25f, parts[i].color);
    }
}

static void spawnParticles(float x,float y,float z, unsigned int col, int n){
    for(int k=0;k<n;k++){
        for(int i=0;i<MAX_PARTICLES;i++) if(!parts[i].active){
            parts[i].active=1; parts[i].x=x; parts[i].y=y; parts[i].z=z;
            parts[i].vx=(rand()%100-50)/80.0f; parts[i].vy=(rand()%100)/80.0f; parts[i].vz=(rand()%100-50)/80.0f;
            parts[i].life=18+rand()%12; parts[i].color=col; break;
        }
    }
}
static void spawnBlast(Fighter *from, Fighter *to, int isUlt){
    const FighterDef *d=&FIGHTERS[from->defIdx];
    for(int i=0;i<MAX_BLASTS;i++) if(!blasts[i].active){
        blasts[i].active=1; blasts[i].owner=(from==&P)?0:1; blasts[i].isUlt=isUlt;
        blasts[i].x=from->x; blasts[i].y=0.5f+from->y+d->height; blasts[i].z=from->z;
        float dx=to->x-from->x, dz=to->z-from->z; float l=sqrtf(dx*dx+dz*dz)+0.001f;
        float sp=isUlt?0.55f:0.38f; blasts[i].vx=dx/l*sp; blasts[i].vz=dz/l*sp; blasts[i].vy=0;
        blasts[i].dmg=isUlt?28:d->power; blasts[i].life=90; blasts[i].color=rgb(d->ki1);
        spawnParticles(blasts[i].x,blasts[i].y,blasts[i].z, rgb(d->ki1), 4);
        break;
    }
}

// ---------- Combat ----------
static void resetFighter(Fighter *f, int defIdx, float x, float z){
    memset(f,0,sizeof(Fighter)); f->defIdx=defIdx; f->x=x; f->z=z; f->y=0; f->hp=100; f->ki=100; f->alive=1; f->yaw=0;
}
static void startFight(void){
    resetFighter(&P, selP, -6, 0);
    resetFighter(&E, selE, 6, 0);
    memset(blasts,0,sizeof(blasts)); memset(parts,0,sizeof(parts));
    timer=99; frame=0; paused=0; state=ST_FIGHT;
}
static void doHit(Fighter *atk, Fighter *def, int dmg){
    if(def->hitCd>0 || def->guard) { if(def->guard) dmg/=4; else return; }
    def->hp -= dmg; def->hitCd=18; def->combo++;
    atk->ki = clampf(atk->ki+18, 0, 700);
    float dx=def->x-atk->x, dz=def->z-atk->z; float l=sqrtf(dx*dx+dz*dz)+0.001f;
    def->x += dx/l*0.9f; def->z += dz/l*0.9f;
    spawnParticles(def->x, 1.5f+def->y, def->z, 0xFFFFFF00, 8);
    if(def->hp<=0){ def->hp=0; def->alive=0; winner=(def==&P)?1:0; state=ST_END; }
}
static void tryTransform(Fighter *f){
    int nxt = FIGHTERS[f->defIdx].nextForm;
    if(nxt>=0 && f->ki>=200){ f->defIdx=nxt; f->ki-=200; spawnParticles(f->x,1.5f,f->z, rgb(FIGHTERS[nxt].aura), 20); }
    else if(f->ki>=600){ f->spark=100; f->ki-=200; }
}

// ---------- IA Ennemi (simple, comme HTML) ----------
static void updateAI(void){
    if(!E.alive) return;
    float d = dist2(E.x,E.z,P.x,P.z);
    float dx=P.x-E.x, dz=P.z-E.z; float l=d+0.001f; dx/=l; dz/=l;
    const FighterDef *ed=&FIGHTERS[E.defIdx];
    // Charge Ki si loin et Ki bas
    if(d>9 && E.ki<300){ E.ki+=1.2f; }
    // Approche
    if(d>2.2f){ E.x+=dx*0.09f*ed->speed; E.z+=dz*0.09f*ed->speed; E.yaw=atan2f(dx,dz); }
    else {
        // Attaque
        if(E.atkCd<=0 && rand()%100<55){
            E.atkCd=22; doHit(&E,&P, ed->power);
        }
        // Tir
        if(rand()%100<3 && E.ki>80){ E.ki-=60; spawnBlast(&E,&P,0); }
        // Transfo
        if(rand()%100<2) tryTransform(&E);
    }
    if(E.atkCd>0) E.atkCd--;
    if(E.hitCd>0) E.hitCd--;
    if(E.dashCd>0) E.dashCd--;
}

// ---------- Main ----------
int main(void){
    setupCallbacks();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    pspDebugScreenInit();
    initGu();
    srand(12345);

    SceCtrlData pad, oldPad; memset(&oldPad,0,sizeof(oldPad));
    int selTimer=0;

    while(1){
        sceCtrlReadBufferPositive(&pad,1);
        int pressed = pad.Buttons & ~oldPad.Buttons;
        oldPad = pad;
        frame++;

        // ----- Menus -----
        if(state==ST_TITLE){
            if(pressed & PSP_CTRL_START){ state=ST_SEL_P; }
            if(pressed & PSP_CTRL_CROSS){ state=ST_SEL_P; }
        } else if(state==ST_SEL_P){
            if(pad.Buttons & PSP_CTRL_LEFT && selTimer<=0){ selP=(selP+N_FIGHTERS-1)%N_FIGHTERS; selTimer=10; }
            if(pad.Buttons & PSP_CTRL_RIGHT && selTimer<=0){ selP=(selP+1)%N_FIGHTERS; selTimer=10; }
            if(pad.Buttons & PSP_CTRL_UP && selTimer<=0){ selP=(selP+4)%N_FIGHTERS; selTimer=10; }
            if(pad.Buttons & PSP_CTRL_DOWN && selTimer<=0){ selP=(selP+N_FIGHTERS-4)%N_FIGHTERS; selTimer=10; }
            if(selTimer>0) selTimer--;
            if(pressed & PSP_CTRL_CROSS){ selE=(selP+1)%N_FIGHTERS; state=ST_SEL_E; }
            if(pressed & PSP_CTRL_CIRCLE){ state=ST_TITLE; }
        } else if(state==ST_SEL_E){
            if(pad.Buttons & PSP_CTRL_LEFT && selTimer<=0){ selE=(selE+N_FIGHTERS-1)%N_FIGHTERS; selTimer=10; }
            if(pad.Buttons & PSP_CTRL_RIGHT && selTimer<=0){ selE=(selE+1)%N_FIGHTERS; selTimer=10; }
            if(selTimer>0) selTimer--;
            if(pressed & PSP_CTRL_CROSS){ startFight(); }
            if(pressed & PSP_CTRL_CIRCLE){ state=ST_SEL_P; }
        } else if(state==ST_END){
            if(pressed & PSP_CTRL_CROSS){ state=ST_SEL_P; }
            if(pressed & PSP_CTRL_START){ state=ST_TITLE; }
        } else if(state==ST_FIGHT){
            if(pressed & PSP_CTRL_START){ paused=!paused; }
            if(!paused){
                // Timer
                if(frame%30==0 && timer>0) timer--;
                if(timer<=0){ winner=(P.hp>=E.hp)?0:1; state=ST_END; }

                // --- Joueur ---
                float ax = pad.Lx-128; float ay = pad.Ly-128;
                if(ax*ax+ay*ay>900){ // deadzone stick
                    float sp=0.14f*FIGHTERS[P.defIdx].speed;
                    if(P.dashCd>0) sp*=2.2f;
                    P.x += ax/128.0f*sp; P.z += ay/128.0f*sp;
                    P.yaw = atan2f(ax/128.0f, ay/128.0f);
                }
                // Vol : Haut/Bas sur D-Pad pour monter/descendre
                if(pad.Buttons & PSP_CTRL_UP) P.y = clampf(P.y+0.08f,0,6);
                if(pad.Buttons & PSP_CTRL_DOWN) P.y = clampf(P.y-0.08f,0,6);
                // Clamp arene
                float dd = sqrtf(P.x*P.x+P.z*P.z); if(dd>ARENA_R){ P.x*=ARENA_R/dd; P.z*=ARENA_R/dd; }
                dd = sqrtf(E.x*E.x+E.z*E.z); if(dd>ARENA_R){ E.x*=ARENA_R/dd; E.z*=ARENA_R/dd; }

                P.guard = (pad.Buttons & PSP_CTRL_R)?1:0;
                if(pad.Buttons & PSP_CTRL_R && P.ki<700) P.ki+=1.0f; // Charge Ki avec R

                // Attaques
                if(P.atkCd>0) P.atkCd--;
                if(P.hitCd>0) P.hitCd--;
                if(P.dashCd>0) P.dashCd--;
                if(P.spark>0) P.spark-=0.4f;
                if(pressed & PSP_CTRL_L){ P.dashCd=14; } // Dash
                if(pressed & PSP_CTRL_SQUARE){ // Leger
                    P.atkCd=14;
                    if(dist2(P.x,P.z,E.x,E.z)<2.6f) doHit(&P,&E, FIGHTERS[P.defIdx].power);
                    else spawnParticles(P.x,1.2f,P.z, 0xFFFFFFFF, 3);
                }
                if(pressed & PSP_CTRL_CROSS){ // Lourd
                    P.atkCd=24;
                    if(dist2(P.x,P.z,E.x,E.z)<3.0f) doHit(&P,&E, FIGHTERS[P.defIdx].power+6);
                }
                if(pressed & PSP_CTRL_CIRCLE){ // Ki / Ultime
                    if(P.ki>=300){ P.ki-=300; spawnBlast(&P,&E,1); pspDebugScreenSetXY(0,0); }
                    else if(P.ki>=60){ P.ki-=60; spawnBlast(&P,&E,0); }
                }
                if(pressed & PSP_CTRL_TRIANGLE){ tryTransform(&P); }
                if(pressed & PSP_CTRL_SELECT){ state=ST_SEL_P; }

                // --- Blasts ---
                for(int i=0;i<MAX_BLASTS;i++) if(blasts[i].active){
                    blasts[i].x+=blasts[i].vx; blasts[i].z+=blasts[i].vz; blasts[i].life--;
                    Fighter *target = blasts[i].owner==0?&E:&P;
                    if(dist2(blasts[i].x,blasts[i].z,target->x,target->z)<1.1f){
                        doHit(blasts[i].owner==0?&P:&E, target, blasts[i].dmg);
                        blasts[i].active=0;
                    }
                    if(blasts[i].life<=0) blasts[i].active=0;
                }
                for(int i=0;i<MAX_PARTICLES;i++) if(parts[i].active){
                    parts[i].x+=parts[i].vx; parts[i].y+=parts[i].vy; parts[i].z+=parts[i].vz; parts[i].vy-=0.02f; parts[i].life--;
                    if(parts[i].life<=0) parts[i].active=0;
                }
                updateAI();
            }
        }

        // ===== RENDU =====
        sceGuStart(GU_DIRECT, list);
        sceGuClearColor(0xFF0B1020);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);

        // Camera 3e personne derriere joueur (comme HTML)
        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(70.0f, 16.0f/9.0f, 0.5f, 100.0f);
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        {
            ScePspFVector3 eye = {P.x - sinf(P.yaw)*9, 4.5f+P.y, P.z - cosf(P.yaw)*9};
            ScePspFVector3 center = {P.x, 1.5f+P.y, P.z};
            ScePspFVector3 up = {0,1,0};
            sceGumLookAt(&eye, &center, &up);
        }
        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        if(state==ST_FIGHT || state==ST_END){
            drawArena();
            if(P.alive) drawCharacter(&P);
            if(E.alive) drawCharacter(&E);
            drawBlastsAndParticles();
        } else {
            // En menu, on montre l'arene + les 2 persos selectionnes pour le style
            drawArena();
            Fighter tmpP, tmpE; resetFighter(&tmpP, selP, -4, 0); resetFighter(&tmpE, selE, 4, 0);
            drawCharacter(&tmpP); drawCharacter(&tmpE);
        }

        // HUD 2D par-dessus (barres HP/Ki) - orthographique
        sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity(); sceGumOrtho(0,480,272,0,-1,1);
        sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
        sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
        sceGuDisable(GU_DEPTH_TEST);
        // On dessine les barres via drawBox en 2D : on reutilise drawBox en mode ortho (z=0)
        // Barre HP Joueur (gauche, haut)
        // Fond noir
        // NOTE: pour rester leger sur R40S, HUD texte via pspDebugScreen apres GU
        sceGuEnable(GU_DEPTH_TEST);
        sceGuFinish(); sceGuSync(0,0);

        // ----- Texte HUD (pspDebugScreen) -----
        pspDebugScreenSetXY(0,0);
        pspDebugScreenSetBackColor(0x00000000);
        pspDebugScreenSetTextColor(0xFFFFFFFF);
        if(state==ST_TITLE){
            pspDebugScreenPrintf("\n\n  Z-ARENA 3D - PSP\n  =================\n\n  Le meme jeu que ton HTML\n  20 persos - Arene 3D\n\n  START / X : Jouer\n  R40S : PPSSPP\n");
        } else if(state==ST_SEL_P){
            pspDebugScreenPrintf("\n  CHOISIS TON PERSO (Gauche/Droite)\n  > %s\n  Attaque : %s\n  HP %d - Puissance %d\n\n  X : Valider  O : Retour\n", FIGHTERS[selP].name, FIGHTERS[selP].special, FIGHTERS[selP].hp, FIGHTERS[selP].power);
        } else if(state==ST_SEL_E){
            pspDebugScreenPrintf("\n  CHOISIS L'ENNEMI\n  Toi : %s\n  Ennemi > %s\n  Attaque : %s\n\n  X : COMBAT !  O : Retour\n", FIGHTERS[selP].name, FIGHTERS[selE].name, FIGHTERS[selE].special);
        } else if(state==ST_FIGHT){
            pspDebugScreenPrintf("%s HP %.0f Ki %.0f/700 %s | TIMER %d | %s HP %.0f Ki %.0f %s\n",
                FIGHTERS[P.defIdx].name, P.hp, P.ki, P.spark>0?"SPARK!":"", timer,
                FIGHTERS[E.defIdx].name, E.hp, E.ki, E.spark>0?"SPARK!":"");
            if(paused) pspDebugScreenPrintf("\n  PAUSE - START pour reprendre\n  SELECT : Menu\n");
            pspDebugScreenPrintf("X:Leger Carre:Lourd Rond:Ki/Tri:Transfo L:Dash R:Garde+Charge\n");
        } else if(state==ST_END){
            pspDebugScreenPrintf("\n\n  %s GAGNE !\n  %s\n\n  X : Rejouer  START : Titre\n", winner==0?FIGHTERS[P.defIdx].name:FIGHTERS[E.defIdx].name, winner==0?"VICTOIRE !":"DEFAITE...");
        }

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }
    return 0;
}
