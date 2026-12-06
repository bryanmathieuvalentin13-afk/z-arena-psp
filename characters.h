#ifndef CHARS_H
#define CHARS_H

typedef struct {
    char id[8];
    char name[28];
    char special[24];
    float height;
    float speed;
    int power;
    int hp;
    unsigned int aura;
    unsigned int ki1;
    unsigned int ki2;
    unsigned int body1;
    unsigned int body2;
    int nextForm;
} FighterDef;

#define N_FIGHTERS 20

static const FighterDef FIGHTERS[N_FIGHTERS] = {
    {"goku","Goku (Ultra 4K)","KAMEHAMEHA !", 1.80f, 1.00f, 10, 100, 0xFFDD33, 0xFFEE66, 0xFFAA22, 0x66CCFF, 0x2266FF, 1},
    {"gs3","Goku Super Saiyan 3","KAMEHAMEHA !", 1.90f, 1.05f, 12, 100, 0xFFCC22, 0xFFEE66, 0xFFAA22, 0xFFE066, 0xFF8800, -1},
    {"mg","Mini Goku","KAMEHAMEHA !", 1.25f, 1.10f, 8, 100, 0xFFDD33, 0xFFEE66, 0xFFAA22, 0x66CCFF, 0x2266FF, 3},
    {"mgs","Mini Goku Super Saiyan","KAMEHAMEHA !", 1.25f, 1.15f, 10, 100, 0xFFCC22, 0xFFEE66, 0xFFAA22, 0xFFE066, 0xFF8800, 4},
    {"bg4","Bebe Goku SSJ4","KAMEHAMEHA !", 1.30f, 1.20f, 13, 100, 0xFF4422, 0xFF8866, 0xFF3300, 0xFF6644, 0xCC1100, -1},
    {"v3","Vegeta SSJ3","BIG BANG !", 1.85f, 1.05f, 12, 100, 0xFFCC22, 0xFFEE66, 0xFFAA22, 0xFFE066, 0xFF8800, 6},
    {"vg","Vegeta SSJ God","FINAL FLASH !", 1.75f, 1.15f, 14, 100, 0xFF3355, 0xFF5577, 0xCC0022, 0xFF4466, 0xDD0033, -1},
    {"kgk","Goku Enfant","KAMEHAMEHA !", 1.25f, 1.10f, 8, 100, 0xFFDD33, 0xFFEE66, 0xFFAA22, 0x66CCFF, 0x2266FF, -1},
    {"buu","Majin Buu","PLANET BURST !", 1.75f, 0.90f, 12, 100, 0xFF66BB, 0xFFAAE6, 0xFF44AA, 0xFF99DD, 0xDD2288, -1},
    {"fz","Freezer","DEATH BEAM !", 1.55f, 1.20f, 11, 100, 0xAA55FF, 0xE6A0FF, 0x9933FF, 0xDD88FF, 0x7A1FD1, -1},
    {"zam","Zamasu Fusionne","HOLY WRATH !", 1.85f, 1.05f, 13, 100, 0x88EE66, 0xC8FF9A, 0x66DD44, 0xB6FF8A, 0x38C038, -1},
    {"gog","Gogeta SSJ","BIG BANG KAMEHA !", 1.85f, 1.25f, 15, 100, 0xFFD633, 0xFFEE77, 0xFFAA22, 0xFFDD44, 0xFF8800, -1},
    {"ui","Goku Ultra Instinct","KAMEHAMEHA ULTRA !", 1.80f, 1.35f, 16, 100, 0xBFD9FF, 0xE6F2FF, 0x9CC8FF, 0xCFE6FF, 0x7FB2FF, -1},
    {"bee","Beerus","HAKAI !", 1.75f, 1.20f, 15, 100, 0xAA66FF, 0xD9A0FF, 0x9B44FF, 0xCC66FF, 0x7A2AD0, -1},
    {"gb","Gohan Beast","BEAST CANNON !", 1.85f, 1.25f, 15, 100, 0xDDDAFF, 0xFFFFFF, 0xCC99FF, 0xEAEAFF, 0xAA88FF, -1},
    {"gtk","Gotenks","GALACTIC DONUTS !", 1.45f, 1.20f, 11, 100, 0xBB88FF, 0xD9A6FF, 0xA060FF, 0xCC88FF, 0x8844FF, -1},
    {"brl","Broly Legendaire","OMEGA BLASTER !", 2.45f, 0.95f, 18, 100, 0x88FF55, 0xB9FF80, 0x66DD33, 0x9DFF66, 0x39B21D, -1},
    {"opc","Piccolo Orange","LIGHT GRENADE !", 2.30f, 1.10f, 14, 100, 0xFF9933, 0xFFC766, 0xFF9A22, 0xFFB347, 0xFF7A00, -1},
    {"pic","Piccolo","SPECIAL BEAM CANNON !", 2.30f, 1.10f, 13, 100, 0xFFF066, 0xFFE866, 0xFFAA22, 0xFFEE44, 0xFF9900, 18},
    {"brs","Broly SSJ","GIGANTIC ROAR !", 2.00f, 1.10f, 16, 100, 0x99FF44, 0xBAFF66, 0x77DD22, 0xAAFF55, 0x44AA11, 16},
};
#endif
