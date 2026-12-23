#include "globals.h"

#include "f1.h"
#include "f2.h"
#include "f3.h"
#include "f4.h"
#include "f5.h"
#include "f6.h"
#include "f7.h"
#include "f8.h"
#include "f9.h"
#include "f10.h"
#include "f11.h"
#include "f12.h"
#include "f13.h"
#include "f14.h"

// Screen VDI handle
int16_t handle;

// This is the 16-colour ST palette
int16_t newpal[16] = {
  0x000, 0x700, 0x007, 0x520, 0x560, 0x050, 0x741, 0x444,
  0x770, 0x077, 0x641, 0x000, 0x707, 0x765, 0x505, 0x777
};

// For restoring TOS palette at exit
int16_t oldpal[16];

// Rectangles used for drawing UI elements
int16_t pxy[8] = {12, 136, 319-75, 199, 12, 134, 319-75, 197};
int16_t bxy[4] = {12, 197, 319-75, 199};
int16_t lxy[4] = {0, 127, 319-75, 128};
int16_t vxy[4] = {255, 0, 255, 199};

MFDB psrc, pdes;
char *savname[] = {"OUTSIDE.DAT", "DEMON.DAT", "TROND.DAT", "CAVE.DAT", "DDEMON.DAT", "DTROND.DAT", "DCAVE.DAT"};
int fromout = 0;
// Flag indicating that the game is already going. Kind of the logical opposite of its name.
// new starts on 0, but becomes 1 when Leveth gives you the opening speech.
int new = 0;
int lev = 0;
int monster = 0, hold = 0;

// "Police" is a flag that is 0 when the police are not after you, but if set to 1 then you are 
// wanted by the police and will be pursued until your death.
int police = 0;

int usedline = 0, prev = 0, prevy = 0;
int row, col = 2;
int grflist[13];
int winroom;

// These functions are called when selecting an action to perform
int (*inverb[])(int pc)  = {
  attack_in, cast_in, examine_in, move_in, drag_eat_in, search_in, take_drop_in, 
  wait_in, exit_in, rob_listen_in, fire_arrow_in, burn_snuff_in, give_in, voice_in
};

int (*outverb[])(int pc) = {
  attack_out, cast_out, examine_out, move_out, drag_eat_out, search_out, take_drop_out, 
  wait_out, exit_out, rob_listen_out, fire_arrow_out, burn_snuff_out, give_out, voice_out
};

int winker = 0, winktime = 0, combat = 0;
char *posture[] = {"All Out", "Standard", "Defensive", "Fall Back"};
char *wordmod[] = {"None", "Low", "Medium", "Severe", "Dead", "Panicked"};

uint8_t putbuf[320];
specbuf_t specbuf;

// Monbuf was 320 chars. 1 to 316 were 79 4-byte structs. 0, 317, 318, 319 I don't know yet.
monbuf_t monbuf[79];
char monbuf_0, monbuf_317, monbuf_318, monbuf_319;

char junk[20];

/* chance, damage, weight */
weapon_t weapon[] = {
  {0, 0, 0},     /* no weapon */
  {60, 12, 10},  /* broad sword */
  {60, 8, 5},    /* scimitar  */
  {60, 6, 5},    /* mace */
  {40, 3, 1},    /* dagger */
  {-1, 12, 8}    /* bow */
};

char *wepname[] = {"", "Broadsword", "Scimitar", "Mace", "Dagger", "Bow"};

// This modifies the weapon hit chance base on the attacker's combat stance vs the defender's.
// Since you cannot actually see what the enemies are choosing, this is basically pointless.
int8_t wepmatx[4][4] = {
  // Attacker is not combat ready: low chance to hit anyone, but does it even matter???
  {0, -40, -40, -40},
  // All-out attack: improved chance to hit against standard, worst against defensive
  {40, 0, 20, -20},
  // Standard attack: improved chance against defensive, worst against all-out
  {40, -20, 0, 20},
  // Defensive attack - improved chance against all-out, worst against standard
  {40, 20, -20, 0} 
};

char *statword[] = {"Points", "Spell", "Good Hand",
                    "Other Hand", " OPTIONS:", "Good Hand",
                    "Other Hand", "Inventory", "  Quit"};
long int saddr;

int mode = 0, dismax;

// [2] = room
int pursuit[3] = {0, 0, 0};

trap_t trigval[80];

char invtrig[20];

char path[64] = "a:*.SAV";

// char *filename = "________.___";
char *spell[] = {
  "Cure", "Search", "Freeze", "Unvenom", "Vorpal",
  "Speed", "Armor", "Disarm", "Bolt", "Thief",
  "Fear", "Fireball", "Blink", "Reveal", "Heal",
  "Prism", "Block", "Charm", "Wallfire", "Destroy",
  "Summon", "Death", "Life", "Teleport",
  "CANCEL"
};

// Spell magic points costs I think
// Note this is not used in the menu display where it just divides by 4
// There are 21 values here, but there are 24 spells. Will adjust:
// char spelunit[] = {0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5};
char spelunit[] = {
  0, 
  1, 1, 1, 1, 1, 
  2, 2, 2, 2, 2, 
  3, 3, 3, 3, 3, 
  4, 4, 4, 4, 4, 
  5, 5, 5, 5
};
char *name[] = {
  "goblin", "skeleton", "spider", "firewolf", "ghost", "thrang", "ghoul", "snake", "vampire",
  "gork", "Melkthrop", "merchant", "bat", "Eirik", "guard", "pedestrian", "Mage Leveth",
  "orc", "crusher", "flamer", "rat", "bartender", "rogue"
};

// Inventory of up to 4 player characters
uint8_t invnpc[4][20];

// Monster types
// see struct permon_t in header
// 25 in array
permon_t permon[] = {
                  {0},
  /* spider */    {1,0,20,2,SPRITE_SPIDER,6,100,0,0,0,0,4,2,95,0,13,{1},{30},{0},{0},1,0,0},
  /* skelly */    {1,0,10,1,85,6,100,0,0,0,0,5,0,101,0,8,{0},{50},{0},{0},1,0,0},
  /* snyke  */    {1,0,50,7,87,6,60,4,100,0,0,5,2,101,0,13,{2},{40},{10},{0},1,0,0},
  
  // 4
  /* dogs   */    {1,0,8,3,89,6, 100,0,0,0,0,3,0,90,0,8,{0},{30},{0},{0},1,0,0},
  /* goblins */   {1,0,14,0,91,10,20,6,80,4,100,4,2,90,0,10,{0},{30},{50},{60},1,0,0},
  /* bats   */    {1,0,10,12,93,8,20,4,100,0,0,2,0,97,0,5,{0},{30},{60},{0},1,0,0},

  // 7
  /* thrang */    {1,0,70,5,95,9,12,0,0,0,0,6,0,101,42,8,{0},{0},{0},{0},1,0,0},
  /* Babaran */   {1,0,50,13,SPRITE_BARBARIAN,0,0,0,0,0,0,3,3,101,0,20,{0},{0},{2},{0}},

  /* Alph? */     {0},
  /* Millie */    {0},

  /* spooks */    {1,0,20,4,103,6,40,0,40,4,100,2,0,100,0,0,{0},{40},{0},{40},1,52,1},
  /* ghouls */    {1,0,20,6,105,10,40,0,0,6,100,5,2,100,0,12,{1},{40},{0},{60},1,0,0},
  /* vampire */   {1,0,60,8,107,20,60,20,80,10,100,3,0,90,0,20,{0},{40},{60},{20},1,56,1},
  /* gork */      {1,0,80,9,109,40,50,30,100,0,0,3,4,100,0,20,{1},{30},{70},{0},1,47,1},
  /* merchant */  {1,0,10,11,108,0,0,0,0,0,0,6,0,0,0,1,{0},{0},{0},{0},5,0,0},
  // 16
  /* Melkthrop */ {1,0,50,10,SPRITE_MELKTHROP,22,16,12,0,0,0,4,100,110,100,5,{0},{0},{0},{0},1,0,1},
  /* cop */       {1,0,20,14,106,10,40,6,80,4,100,4,1,85,0,8,{0},{30},{50},{30},1,0,0},
  /* pedest */    {1,0,10,15,SPRITE_DISCO_QUEEN,0,0,0,0,0,0,5,0,10,0,2,{0},{0},{0},{0},6,0,0},
  /* Lev */       {1,0,100,16,SPRITE_LEVETH_BED,12,16,22,0,0,0,6,100,110,126,2,{0},{0},{0},{0},7,0,1},
  /* orc */       {1,0,18,17,102,24,30,16,70,12,100,4,2,96,0,12,{0},{30},{60},{10},1,0,0},
  /* crusher */   {1,0,60,18,113,20,100,0,0,0,0,3,4,101,0,20,{0},{50},{0},{0},1,0,1},
  /* flamer */    {1,0,20,19,114,12,0,0,0,0,0,3,0,101,50,0,{0},{0},{0},{0},1,0,1},
  /* rat */       {1,0,12,20,119,10,20,0,0,6,100,2,0,101,0,4,{0},{50},{0},{80},1,0,0},
  /* barten */    {1,0,20,21,115,8,100,0,0,0,0,4,1,95,0,10,{0},{40},{0},{0},7,0,0},
  /* rogue */     {1,0,35,22,120,20,30,16,70,12,100,3,4,96,0,12,{0},{60},{60},{60},7,0,0}
};

// Storekeepers
sellist_t selllist[] = {
  // 0 = item that they sell
  // 1 = minimum price they will accept
  // 2 = 
  // 3 = 0 if friendly, 1 if less friendly, 2 if they like you, -1 if they hate you
  {OBJECT_TORCH, 3, 5, 0},
  {OBJECT_SCIMITAR, 10, 20, 0},
  {OBJECT_POWER_VIAL, 25, 35, 0},
  {OBJECT_BOW, 20, 30, 0}
};

char weight[41] = {
  0,-1,4,7,10,17,-1,18,8,-1,-1,20,-1,-1,16,8,8,-1,7,8,
  -1,-1,16,20,-1,-1,-1,8,-1,14,-1,-1,-1,-1,-1,-1,-1,-1,-1,
  -1,12
};

// Low damage, medium damage, heavy damage, dead, poisoned, charmed
char *mod[] = {"0", "L", "M", "H", "X", "P", "C"};

int16_t crudbuf[65];
char *stuff[] = {
  "",
  "                    "
};

char *errmsg[] = {
                   "",
                   "[1][That path is blocked!|     Try again!][OK]",
                   "[1][That's the same square!|      Try again!][OK]",
                   "[1][ That square can't be | seen. Try again!][OK]",
                   "[1][ There is nothing to  | examine. Try again!][OK]",
                   "[1][  The object must be  | adjacent. Try again!][OK]",
                   "[1][ There is nothing to  |  take.  Try again!][OK]",
                   "[1][ The inventory is too | full.  Drop something.][OK]",
                   "[1][ There is no character|  there. Try again!][OK]", 
                   "[1][  The target must be  | adjacent. Try again!][OK]",
                   "[1][ The inventory is empty.|  Try something else!][OK]", // 10 - not used
                   "[1][ The location must be | adjacent. Try again!][OK]",
                   "[1][ The object | is closed!][OK]",
                   "[1][  Insufficent spell  |  units!  Try again!][OK]",
                   "[1][ There is nothing to | disarm! Try again!][OK]", // not used
                   "[1][ There is no exit! |   Try again!][OK]",
                   "[2][ Will the object  |    be taken? ][Yes| No]",
                   "[2][ Do you wish to  ][Abort|Quit|File]",
                   "[1][ Read/Write failure. ][OK]",
                   "[2][ Do you wish to      ][Stop|Save|Load]",
 /* #20 errmsg */  "[1][  No weapon in hand! ][OK]",
                   "[1][ A bow must be FIRED!][OK]", // not used
                   "[1][  A bow requires  | two free hands!][OK]",
                   "[1][ There is no   | object there!][OK]",
                   "[1][ This object is   | immoveable!][OK]",
                   "[1][ There is nothing | to rook/snoop!][OK]",
                   "[1][   There are no   | torches left!][OK]", // not used
                   "[1][ There is nothing |   in hand!][OK]",
/* 28 */           "[1][ Insufficient   | magic ability!][OK]",
                   "[1][  Hands are full! ][OK]",
                   "[1][ No bow or arrows ][OK]",
                   "[2][  Which hand's object? ][Good |Other]",
                   "[1][ Insufficient Disk Space! |    Fatal Error! | Program Shutdown!][OK]",
                   "[1][ The attempted restore does |  NOT match current dungeon! ][OK]"
};

/* target - domsg index - speltime */
// Target:
// 0 - No target
// 1 - Monster
// 2 - Object
// 3 - Player
char spelinfo[24][3] = {
  {3, TARGET_PLAYER, 6 },  /* cure light wounds */
  {0, 0, 6 },  /* search */
  {1, TARGET_PLAYER, 6 },  /* freeze */
  {3, TARGET_PLAYER, 6 },  /* unvenom */
  {3, TARGET_PLAYER, 6 },  /* vorpal */
  {3, TARGET_PLAYER, 6 },  /* speed */
  {3, TARGET_PLAYER, 6 },  /* armor */
  {2, TARGET_OBJECT, 6 },  /* disarm */
  {1, TARGET_PLAYER, 6 },  /* bolt */
  {2, TARGET_OBJECT, 6 },  /* unlock */
  {1, TARGET_PLAYER, 6 },  /* fear */
  {1, TARGET_PLAYER, 8 },  /* fireball */
  {3, TARGET_PLAYER, 8 },  /* blink */
  {0, 0, 10 }, /* reveal */
  {3, TARGET_OBJECT, 15 }, /* heal */
  {1, TARGET_PLAYER, 10 }, /* prism */
  {2, TARGET_OBJECT, 6 },  /* block */
  {1, TARGET_PLAYER, 10 }, /* charm */
  {0, TARGET_PLAYER, 10 }, /* firewall */
  {2, TARGET_OBJECT, 8 },  /* destroy */
  {0, TARGET_PLACE, 20 }, /* summon */
  {1, TARGET_PLAYER, 8 },  /* death */
  {2, TARGET_PLAYER, 30 }, /* life */
  {0, 0, 10}   /* teleport */
};

char *com[] = {
  "the ",
  "  place",
  "  object",
  "  target",
  "   spot",
  "   exit",
  "   item",
  "   item"
};

char fname[] = "grafx.dat";

// Player name.
char pname[20];

/* load the collection of trees into memory */
char *verblist[] = {
  "Cast ",
  "Examine",
  "Drag/Eat",
  "Search",
  "Take/Drop",
  "Wait",
  "X-it",
  "Rook/Snoop",
  "Fire Arrow",
  "Burn/Snuff",
  "Give",
  "Voice",
  "Quit/File"
};

// X, Y, then 7-byte structure
//   0 =
//   1 = visible object
//   2 =
//   3 = invisible object
//   4 =
//   5 =
//   6 =
//   7 =
zline_t zline[16][8];                    

room_data_t new_rumdata[80];

room_zero_data_t room_zero;

uint8_t triglist[25];

// This was declared as [18][9] but is accessed as [19][9] in trapaux.c
// crumobj[][] is used to hold data about objects in the current room
// hence "current room objects" -> crumobj
room_object_t crumobj[19];
// The first dimension is the objects in the room.
// 0 - unknown
// 1..13  - 13 room objects like furniture copied from rumdata[]
// 14..18 - Blanked out to zeroes on room entry

// Each 9-byte object structure is copied from rumdata:
// 0      - object ID
//          ...object ID is an index into obj[] for names, for example
//          ...and into bitmap data too
// 3 - (for doors) the room number that it leads to
// 6 - object X coord
// 7 - object Y coord
// 8 - if the object is visible

// Only used once - in cinput.c
attack_t att[] = {
  {"","",""},
  /* spidey*/        {"bite/all","",""},
  /* skelly*/        {"blade/all","",""},
  /* snake */        {"crush/all","bite/std","bite/def"},
  /* dogs */         {"bite/all","",""},
  /* goblin*/        {"mace/all","mace/std","mace/def"},
  /* bat*/           {"bite/all","claw/std",""},
  /* thrang*/        {"","",""},
  /* Bab */          {"","",""},
  /* */              {"","",""},
  /* */              {"","",""},
  /* spook */        {"drain/all","","drain/def"},
  /* ghoul */        {"bite/all","","claw/def"},
  /* vampire */      {"bite/all","strike/std","glare/def"},
  /* gork */         {"spray/all","slash/std",""},
  /* merchant */     {"","",""},
  /* melkthrop */    {"","",""},
  /* cop */          {"club/all","club/std","club/def"},
  /* ped */          {"","",""},
  /* Lev */          {"","",""},
  /* orc */          {"slash/all","slash/std","slash/def"},
  /* crush */        {"crush/all","",""},
  /* flamer */       {"","",""},
  /* rat */          {"bite/all","","bite/def"},
  /* bar */          {"club/all","",""},
  /* rogue */        {"blade/all","blade/std","blade/def"}
};

char *monmsg[] = {
"-> The goblin, a look of inhuman brutality gripping its face, \
storms toward %s swinging a mace and chanting 'Melkthrop! Melkthrop!'.",
"-> The skeleton lurches crazily across the floor, brandishing its \
rusty scimitar at %s, an unholy light emanating from its empty eyesockets.",
"-> The spider exudes a rank odor, a mixture of decomposing flesh and \
venom.  Its seven red eyes gleam malevolently as it scuttles across the \
floor toward %s.",
"-> The firewolf, its fangs bared in a vicious snarl, bounds across the floor \
toward %s.",
"-> The ghost wails an ethereal cry of insatiable hunger for life as it floats \
toward %s.",
"-> The thrang, a dessicated corpse clad in rotting regal garments, glares at \
%s with glowing red eyes set in sunken sockets. Once a great mage, it has \
passed into a state of undead through arcane and evil magics.",
"-> The ghoul slavers, a charnel house stench reeking from its mottled flesh, \
as it staggers after %s.",
"-> The snake writhes in a reptilian frenzy as it slithers after %s.",
"-> The vampire, its eyes glowing in a once-patrician face, advances toward \
%s, exuding a paralyzing charm.",
"-> The enormous gork, a constant stream of poisonous saliva coursing from its \
mouth and its talons flicking, advances after %s. Gorks are renowned for their\
 resistance to magic of all forms.",
"-> Melkthrop, a major but somewhat small-minded demon from the lower planes \
of Hell, prepares to hurl a spell at %s.",
"-> The merchant, a look of avarice apparent despite an unctuous smile, \
peers hopefully at %s's goldpouch.",
"-> The screeching bat, slavering and gnashing its sharp ratlike teeth, \
flutters after %s!",
"-> Eirik Bloodaxe, heir to the western provinces of Nordheim, stands stolidly \
surveying the room. His incredible strength is already a legend throughout \
Avecta, as is his loyalty to friends and his hatred toward foes.",
"-> The taciturn guard, armed with a large truncheon, comes directly at \
%s!",
"-> The pedestrian is busy about some urgent affair.",
"",
"-> The orc, a definite bruiser, ambles toward %s, confidently brandishing \
his tulwar!",
"-> The enormous crusher, gigantic and simple-minded, has only one thought: \
to heave his bulk on top of %s, inflicting vast damage!",
"-> The flamer, formerly sole tenant of the cavern, is a sentient fire. \
It hisses and crackles at %s!",
"-> The rat, its sharp teeth snapping, rears on its backlegs, hissing and \
spitting at %s!",
"-> The bartender has a rosy glow from sampling too much of his wares.  Closer \
examination reveals a fair amount of strength beneath an amiable surface.",
"-> The rogue, noticing %s's interest, issues a gesture of contempt."};

// The number of the current room and the index into rumdata[]
// But after refactoring: the index into new_rumdata[] plus one
int crum;

// Sprite data for 200 sprites, each 16x16 (128 bytes) with 2 wasted bytes
// Room objects, doors, items, monster sprites (including the player)
sprite_t bitmap[200];
sprite_t fillpic[41];

int storbuf[12][130], num;
int time = 0;

// This is a graphics buffer for a sprite
int firebuff[130];
int16_t contrl[12], intin[128], intout[128], ptsin[128], ptsout[128];
int16_t work_in[11], work_out[57];
char *obj[] = {
  "",
  "door",
  "chair",
  "bed",
  "desk",
  "stove", // 5
  "altar",
  "bookshelf",
  "table",
  "fireplace",
  "statue", // 10
  "garbage heap",
  "trapdoor",
  "tapestry",
  "throne",
  "urn", // 15
  "chest",
  "hole",
  "barrel",
  "skeleton",
  "stairs which go down", // 20
  "stairs which go up",
  "laboratory table",
  "bathtub",
  "lamp post",
  "ectoplasmic converter", // 25
  "fountain",
  "bench",
  "iron gate",
  "table with food",
  "bush", // 30
  /*31*/
  "orc machine",
  "X-shaped rune",
  "sign",
  "announcement",
  "Red Lion", // 35
  "fire",
  "wrecked wagon",
  "",
  "",
  "dead Eirik", // 40 
  "broadsword", // ---------------- everything before this point can block your movement
  "scimitar",
  "mace",
  "dagger",
  "bow", // 45
  "bone key",
  "button",
  "old key",
  "rune",
  "black key", // 50
  "tongs",
  "rod",
  "bottle",
  "poster",
  "potion", // 55
  "garlic bud",
  "device",
  "bag",
  "note",
  "note", // 60
  "old bone",
  "large book",
  "vile key",
  "magic tome",
  "mask", // 65
  "black ball",
  "note",
  "note",
  "power vial",
  "bag", // 70
  "","","","",
  "", // 75
  "","","","",
  "seekshard", // 80
  "torch",
  "","","",""
};

int outside, dungeon;

char eats[] = {
  0, 0, 0, 0, 0,
  0, 1, 1, 1, 0,
  1, 0, 0, 1, 0,
  1, 1, 0, 0, 0,
  0, 0, 0, 0, 0,
  0, 0, 0, 0, 1,
  1, 0, 0, 0, 0,
  0, 0, 0, 0, 0,
  0
};


// Screen logical address
uint16_t *addr;

char *get_name(int creature) {
  if (IS_PLAYER(creature)) {
    return pname;
  }

  return name[new_curmon2[creature].monster.name_id];
}