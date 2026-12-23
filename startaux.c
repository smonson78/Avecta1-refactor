#include "tos_compat.h"

#include "globals.h"
#include "gemdefs.h"
#include "title.h"
#include "mouse_off.h"
#include "caux.h"
#include "startaux.h"
#include "mouse_on.h"
#include "text.h"
#include "cinput.h"
#include "texwin.h"
#include "curmon.h"
#include "debug.h"
#include "fileio.h"

#include "tos_compat.h"

void domsg(int i) {
  int x = 256, y = 8, w = 64, h = 40;
  char scratch[10];

  top(2);

  int16_t pxy[10] = {
    256, 8,  // Top corner of rectangle
    319, 8,  // Horizontal line to the top right corner
    319, 48, // Vertical line down to bottom right
    256, 48, // Horizontal line back to the bottom left
    256, 8   // Back up to the original point
  };

  Vsync();
  vbl_animation_off();
  form_dial(0, 0, 0, 0, 0, x, y, w, h);
  form_dial(1, 0, 0, 0, 0, x, y, w, h);
  v_pline(handle, 5, pxy);
  textsix(1, 259, 17, 7, "  Point");
  textsix(1, 259, 25, 8, "  at the");
  sprintf(scratch, "%s", com[i]);
  textsix(1, 259, 33, strlen(scratch), scratch);
  Vsync();
  vbl_animation_on();
}

void undomsg() {
  int x = 255, y = 0, w = 64, h = 40;

  Vsync();
  vbl_animation_off();
  form_dial(2, 0, 0, 0, 0, x, y, w, h);
  top(1);
  clrinp();
  Vsync();
  vbl_animation_on();
}

// Flag = 1 means "draw the text window and then return"
int init(int flag) {
  int i;
  char val[3];
  uint8_t *c;

  debug_printf("> init()\n");

  // Move cursor to position (1, 1), then clear screen to end
  vs_curaddress(handle, 1, 1);
  v_eeos(handle);

  check_curmon("init after clearing screen");
  row = 17;
  if (flag == 1) {
    texwin();
    debug_printf("< leaving init() early because flag was 1\n");
    return 1;
  }

  dungeon = DUNGEON_KILKANEY;
  outside = 0;

  debug_printf("init() setting curmon\n");
  // Clear out all the monsters, but not the four player character slots 0-3
  for (i = 4; i < 12; i++) {
    // From 4 to 11 ( in a [0 .. 11] block)
    // c = curmon[i];

    // Clear the entire line of 60 chars
    // for (j = 0; j < 60; j++) {
    //   *(c+j) = 0;
    // }
    memset(curmon[i], 60, 0);
    memset(&new_curmon[i], 60, 0);
  }

  check_curmon("init after clearing curmon[]");

  // Initialise to zero all of pursuit[3]
  // for (i = 0; i < 3; pursuit[i++] = 0)
  //   ;
  pursuit[0] = 0;
  pursuit[1] = 0;
  pursuit[2] = 0;

  c = curmon[0];
  //curmon_t *new_c = &new_curmon[0];

  crum = -1;

  c[0] = 1;
  player->in_use = 1;

  // Maybe starting stats on the player.
  c[46] = c[45] = c[31] = c[32] = c[33] = c[34] = c[35] = c[1] = 0;
  player->other_hand = 0;
  player->good_hand = 0;
  player->intelligence_routine = 0;
  // new_c->poison_mode_1 - 0; // We're setting it again in a sec
  //new_c->unknown33 = 0; // We're setting it again in a sec
  player->unknown34 = 0;
  player->stink_lines = 0;
  player->damage = 0;

  // "dungeon" number
  c[59] = 2;

  c[42] = 20;
  c[41] = 0;
  c[32] = 2;
  c[33] = 4;
  player->dungeon = DUNGEON_KILKANEY;
  
  // These are the correct player_t versions:
  // new_c->unlit_torches = 20;
  // new_c->lit_torch_turns = 0;
  // These are the curmon_t versions:
  player->unlit_torches = 20;
  player->lit_torch_turns = 0;

  player->poison_mode_1 = 2;  
  player->unknown33 = 4;

  // Big version of player character
  c[4] = 81;
  player->sprite_id = 81;

  check_curmon("init after setting some things in curmon");

  // Clear all of invnpc[4][20]
  // for (j = 0; j < 4; j++) {
  //   for (i = 0; i < 20; i++) {
  //     invnpc[j][i] = 0;
  //   }
  // }
  memset(invnpc, 4 * 20, 0);

  invnpc[0][0] = 1;
  invnpc[0][2] = 42;

  c[44] = 50;
  player->arrows = 50;
  c[47] = 0;
  player->poisoned = 0;

  // Starting gold
  c[49] = 50;
  player->gold_amount = 50;

  if (flag == 2) {
    c[14] = 6 * c[51];
    player->spell_units = 6 * player->magic_level;
    texwin();
    return 1;
  }

  val[0] = 10;
  val[1] = 3;
  val[2] = 1;

  c[37] = 5 + 20 * val[2]; // always 25
  c[50] = 3 + 2 * val[1];  // always 9
  c[14] = 6 * val[0];      // always 60
  c[51] = val[0];          // always 10
  c[2] = 50;
  c[11] = 4;

  // Base stats!
  player->perception = 25;
  player->physical_strength = 9;
  player->spell_units = 60;
  player->magic_level = 10;
  player->max_health = 50;
  player->speed = 4;

  check_curmon("init near end");

  debug_printf("init() drawing texwin\n");
  texwin();
  debug_printf("init() done drawing texwin\n");

  usedline = 0;
  hold = 0;

  return 0;
}
// Misleading name. This initialises monsters, not rooms
int ruminit()
{
  debug_printf("> ruminit()\n");
  // Everything except the player
  uint8_t *c = curmon[1];
  curmon_t *new_c = &new_curmon[1];

  // Zero out 660 bytes which is everything in curmon from [1] to the end.
  //for (i = 0; i < 660; *(c + (i++)) = 0) {
  //}
  memset(c, 0, 660);
  memset(new_c, 0, sizeof(curmon_t) * 11);

  if (!loadnew()) {
    mouse_on();
    Setpalette(oldpal);
    Vsync();
    form_alert(1, "[1][There are data files missing!][OK]");
    mouse_off();
    return 1;
  }

  debug_printf("< ruminit()\n");
  return 0;
}

int error(int i) {
  Vsync();
  vbl_animation_off();
  mouse_on();
  i = form_alert(1, errmsg[i]);
  mouse_off();
  Vsync();
  vbl_animation_on();
  return i;
}

// This must return int32_t as it's a parameter to xbios_supexec()
int32_t savpal() {
  for (int i = 0; i < 16; i++) {
    oldpal[i] = SHIFTER_PALETTE[i];
  }
  return 0;
}

// Player died and is coming back to life
int console() {
  int i;
  uint8_t *c = curmon[0];
  // curmon_t *new_c = &new_curmon[0];

  for (i = 1; i < 17; i++) {
    vs_curaddress(handle, i, 1);
    v_eeol(handle);
  }

  for (i = 17; i < 26; i++) {
    vs_curaddress(handle, i, 31);
    v_eeol(handle);
  }

  for (i = 17; i < 26; i++) {
    vs_curaddress(handle, i, 1);
    printf(" ");
  }

  vsf_interior(handle, 1);
  vsf_color(handle, 2);
  v_contourfill(handle, 300, 10, -1);
  mouse_on();

  if (dungeon == 2 && police) {
    form_alert(1, "[1][The blond man murmurs |`Unworthy soul!    |No resurrection!   "
      "|You violate the law!'][Death!]");
    return 0;
  }

  new = 0;
  loadnew();
  new = 1;
  c[30] = 29;
  player->current_room = ROOM_ID_LEVETHS_HOUSE;

  form_alert(1,"[1][The blond man murmurs  |`Resurrection again... |My strength fails me..."
    "|Such a great distance...|So little time.' ][ Once more ]");

  specbuf.lev = 1;
  mouse_off();
  Setpalette(newpal);
  Vsync();
  init(2);

  return 3;
}

// Endgame
void congratulate() {
  int i;
  int16_t rgb[3];

  Vsync();
  vbl_animation_off();
  vs_curaddress(handle,1,1);
  v_eeos(handle);
  vs_curaddress(handle,5,1);

  printf("\n%s appears in the peaceful",&pname[0]);
  printf("\ncountryside around the abbey's entrance."); 
  printf("\nBirds sing again, the sun shines, and");
  printf("\nthe air seems so clean and fresh.");
  printf("\nIt's as if the whole world is ");
  printf("\ncelebrating %s's great...",pname);
  printf("\n");
  printf("\n[More...]");
  Bconin(2);

  vs_curaddress(handle,1,1);
  v_eeos(handle);
  rgb[0] = rgb[1] = rgb[2] = 0;
  vs_color(handle,0,rgb);
  Vsync();
  prntbig("VICTORY OVER",4,1);
  prntbig(" MELKTHROP!",4,5);

  // Flash some colours
  // This looks like stripes on an Atari because of the colour changing during the frame generation, 
  // but plain flashing under SDL.
  do {
    rgb[0] = Random();
    rgb[1] = Random();
    rgb[2] = Random();
    rgb[0] %= 1000;
    rgb[1] %= 1000;
    rgb[2] %= 1000;  
    vs_color(handle, 2, rgb);
    i = Bconstat(2);
  } while (i == 0);
  Vsync();
}


// Load data for a NEW game as opposed to from a save game.
// This also runs (with new=1) when switching dungeons, and from ruminit().
int loadnew() {
  // The player
  uint8_t *c = curmon[0];

  check_curmon("at start of loadnew");

  int fhandle, i, old, d1 = 0, d2 = 0, d3 = 0, flag = 0;

  old = dungeon;

  // This codepath is for when the game is first starting up.
  if (new == 0) {
    if (specbuf.dirty_dungeon[DUNGEON_MONASTERY]) {
      flag = 1;
    }

    police = 0;

    c[55] = 53;
    c[56] = 3;
    c[57] = 3;
    c[59] = 2;
    player->unknown55 = 53;
    player->unknown56 = 3;
    player->unknown57 = 3;
    player->dungeon = DUNGEON_KILKANEY;

    // All shopkeepers start with indifference to the player
    for (i = 0; i < 4; i++) {
      selllist[i].attitude = 0;
    }

    // for (i = 1; i < 320; i += 4) {
    for (i = 0; i < 79; i++) {
      // if (old == 2 && !flag && lev > 0 && monbuf[i] == 112) {
      if (old == 2 && !flag && lev > 0 && monbuf[i].sprite_id == SPRITE_LEVETH_BED) {
        continue;
      }

      // This is weird. Zero out offset i + 0 and i + 2. Skip 1 and 3.
      // for (j = 0; j < 4; j++) {
      //   monbuf[i + (j++)] = 0;
      // }
      monbuf[i].sprite_id = 0;
      monbuf[i].damage = 0;
    }

    // Clear "dirty" flags on the three dungeons
    specbuf.dirty_dungeon[0] = 0;
    specbuf.dirty_dungeon[1] = 0;
    specbuf.dirty_dungeon[2] = 0;

    specbuf.dungeon = DUNGEON_KILKANEY;

    if (flag) {
      lev = 1;
    } else {
      lev = 0;
    }
  } else {
    lev = 1;
  }

  debug_printf("In loadnew, this is dungeon %d\n", dungeon);

  if (dungeon != 0 && new != 0) {
    /* gotta set the dirty flag on that dungeon */
    specbuf.dirty_dungeon[dungeon - 1] = 1;

    // It wants us to save a bunch of data to a file here.
    // Because of the line above, and the fact that dungeon is only ever 0 or 2, this will always 
    // be savname[5] which is DTROND.DAT
    char *filename = savname[dungeon + (3 * specbuf.dirty_dungeon[dungeon - 1])];

    // fhandle = Fopen(savname[dungeon + (3 * specbuf[30 + dungeon])], 1);
    fhandle = Fopen(filename, 1);
    if (fhandle < 0) {
      // fhandle = Fcreate(savname[dungeon + (3 * specbuf[30 + dungeon])], 0);
      fhandle = Fcreate(filename, 0);
    }

    if (fhandle < 0) {
      return 0;
    }

    //if (Fwrite(fhandle,(long)12560,rumdata) < 12560 ||
    if (Fwrite(fhandle, (long)157, &room_zero) < 157 ||
      Fwrite(fhandle, (long)12403, &new_rumdata[1]) < 12403 ||
      Fwrite(fhandle, (long)320, putbuf) < 320 ||
      Fwrite(fhandle, (long)480, trigval) < 480 ||
      Fwrite(fhandle, sizeof(specbuf), &specbuf) < sizeof(specbuf) ||
      // Fwrite(fhandle, (long)320, monbuf) < 320) {
      Fwrite(fhandle, 1, &monbuf_0) < 1 ||
      Fwrite(fhandle, sizeof(monbuf), monbuf) < sizeof(monbuf) ||
      Fwrite(fhandle, 1, &monbuf_317) < 1 ||
      Fwrite(fhandle, 1, &monbuf_318) < 1 ||
      Fwrite(fhandle, 1, &monbuf_319) < 1) {
        Fclose(fhandle);
        return 0;
    }

    Fclose(fhandle);
  }

  // dungeon = c[59];
  dungeon = player->dungeon;

  // Load entirety of GRAFX.DAT into bitmap[]
  // This has 200 sprite and object images in it.
  if (load_inside_sprites(200)) {
    return 0;
  }

  if (load_inside_fill_tiles()) {
    return 0;
  }

  if (dungeon == 0) {
    // Small guy with red pants and grey shirt
    c[4] = 125;
    player->sprite_id = 125;

    // if (c[47] > 0 && c[14] > 0) {
    // If you leave a dungeon poisoned, and you have some magic power left, automatically cure the poison
    if (player->poisoned && player->spell_units) {
      c[47] = 0;
      player->poisoned = 0;
    }

    // Lose your current burning torch if you have one
    c[41] = 0;
    player->lit_torch_turns = 0;

    if (load_outside_fill_tiles(40)) {
      return 0;
    }
  } else {
    // Big size player sprite
    c[4] = 81;
    player->sprite_id = SPRITE_PLAYER_NORMAL;
  }

  // Fclose(fhandle);

  if (dungeon != 0) {
    debug_printf("dungeon == %d\n", dungeon);
    debug_printf("specbuf.dirty_dungeon[%d] == %d\n", dungeon - 1, specbuf.dirty_dungeon[dungeon - 1]);

    // Now open TROND or DTROND.DAT (depending on specbuf[32]) for reading:
    char *filename = savname[dungeon + (3 * specbuf.dirty_dungeon[dungeon - 1])];
    fhandle = Fopen(filename, 0);
  } else {
    // OUTSIDE.DAT
    fhandle = Fopen(savname[0], 0);
  }

  if (fhandle < 0) {
    return 0;
  }

  d1 = specbuf.dirty_dungeon[DUNGEON_MONASTERY - 1];
  d2 = specbuf.dirty_dungeon[DUNGEON_KILKANEY - 1];
  d3 = specbuf.dirty_dungeon[DUNGEON_CAVE - 1];

  // Load initial rumdata into both arrays
  //Fread(fhandle,(long)12560, new_rumdata);
  Fread(fhandle, sizeof(room_zero), &room_zero);
  Fread(fhandle, (long)12403, &new_rumdata[1]);

  // Check room unknown_xy usage
  int max = 0;
  int max_room = crum;
  for (int ro = 1; ro < 80; ro++) {
    
    uint8_t count = 0;
    while (new_rumdata[ro].room_unknown_xy[count] != new_rumdata[ro].room_oldxy && count < 16) {
      count++;
    }
    
    if (count > max) {
      max_room = ro;
      max = count;
    }
  }
  debug_printf("--> maximum room_unknown_xy for room %d was %d\n", max_room, max);

  // Copy to legacy rumdata[]
  //memcpy(rumdata, new_rumdata, 12560);
  // Special room zero data
  //memcpy(rumdata, &room_zero, 157);
  // check_rumdata(); 

  Fread(fhandle, sizeof(putbuf), putbuf);
  Fread(fhandle, sizeof(trigval), trigval);
  Fread(fhandle, sizeof(specbuf), &specbuf);
  
  if (dungeon != DUNGEON_NONE && specbuf.dirty_dungeon[dungeon - 1]) {
    // Fread(fhandle, sizeof(monbuf), monbuf);
    Fread(fhandle, 1, &monbuf_0);
    Fread(fhandle, sizeof(monbuf), monbuf);
    Fread(fhandle, 1, &monbuf_317);
    Fread(fhandle, 1, &monbuf_318);
    Fread(fhandle, 1, &monbuf_319);

  } else {
    if (new || dungeon == DUNGEON_NONE) {

      // for (i = 0; i < 320; i++) {
      //   monbuf[i] = 0;
      // }
      memset(monbuf, 0, sizeof(monbuf));
    }
  }

  if (flag) {
    // Not sure what this comment means yet. Puts you back at the start of the game again.
    /* got killed outside of Kilkaney */
    // monbuf[1] = 112;
    // monbuf[2] = 30;
    // monbuf[4] = 38;
    monbuf[0].sprite_id = SPRITE_LEVETH_BED;
    monbuf[0].room_number = ROOM_LEVETH_MONOLOGUE;
    // monbuf[0].position_xy = 38;
    monbuf[0].position_xy = ENCODE_XY_POSITION(6, 2);
  }

  Fclose(fhandle);
  dismax = specbuf.dismax;
  c[24] = specbuf.player_x;
  c[25] = specbuf.player_y;
  player->x = specbuf.player_x;
  player->y = specbuf.player_y;

  check_curmon("after loading file");

  winroom = specbuf.winroom;
  c[30] = specbuf.current_room;
  player->current_room = specbuf.current_room;

  police = specbuf.unknown34;
  specbuf.dirty_dungeon[0] = d1;
  specbuf.dirty_dungeon[1] = d2;
  specbuf.dirty_dungeon[2] = d3;

  if (old != 0 && new == 1) {
    specbuf.dirty_dungeon[old - 1] = 1;  /* inform this dungeon the old one is dirty */
  }

  if (new == 0 && lev != 0 ) {
    c[24] = 6;
    c[25] = 3;
    player->x = 6;
    player->y = 3;

    lev = 1;
    specbuf.lev = 1;
  }

  // Just the player characters (but not the player)
  for (i = 1; i < 4; i++) {
    // If character is "in use"
    if (curmon[i][0] == 1) {
      curmon[i][30] = -2;
      players[i].current_room = -2;
    }
  }

  // Now blank out all the data for just the monsters
  for (i = 4; i < 12; i++) {
    //c = curmon[i];
    // for (j = 0; j < 60; j++) {
    //   c[j] = 0;
    // }
    memset(&curmon[i], 0, sizeof(curmon_t));
    memset(&new_curmon[i], 0, sizeof(curmon_t));
  }

  // Reduced because of overflowing the array
  // for (i = 0; i < 20; i++) {
  for (i = 0; i < 19; i++) {
    invtrig[i] = specbuf.unknown1[i];
  }

  crum = -1;
  check_curmon("at the end of loading");

  return 1;
}  
