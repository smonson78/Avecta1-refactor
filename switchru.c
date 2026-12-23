#include "globals.h"
#include "gemdefs.h"
#include "trigtrol.h"
#include "words.h"
#include "caux.h"
#include "dist.h"
#include "rumdraw.h"
#include "torches.h"
#include "dorep.h"
#include "start.h"
#include "blt.h"

#include "debug.h"

#include "tos_compat.h"

void stormon();
int getmon(int room);

// Switch room, and the associated housekeeping
int switchrum() {
  int d, i, j, x = 0, y = 0, xn, yn, oldrum;

  debug_printf("> switchrum()\n");
  check_curmon("switchrum start");

  // uint8_t *r = rumdata[crum];
  room_data_t *new_r = &new_rumdata[crum];

  uint8_t *c;
  curmon2_t *new_c;
  room_object_t *object;
  uint8_t *p = curmon[0];

  char pan[12];

  if (crum != player->current_room && crum != -1 && !outside) {
    for (i = 0; i < 13; i++) {
      
      object = &crumobj[i + 1];

      // Each of these iterations is for one object inside the current room.
      // Copy 9 bytes for each
      // for (j = 0; j < 9; j++) {
      //   // Copy the objects data from the current room array data back into storage in rumdata[]
      //   // Maybe because we're leaving the room which suggests p[30] is a room number
      //   // r[31 + (9 * i) + j] = c[j];
      //   new_r->object[i].unknown[j] = c[j];
      // }
      memcpy(&new_r->object[i], object, sizeof(room_object_t));
    }

    // Init pursuit[3] to all zeroes
    // for(i=0;i<3;pursuit[i++] = 0)
    //   ;
    pursuit[0] = 10;
    pursuit[1] = 0;
    pursuit[2] = 0;

    for (i = 1; i < 12; i++) {
      c = curmon[i];
      new_c = &new_curmon2[i];
      c[35] = 0;
      new_c->monster.stink_lines = 0;

      if (c[0] == 1 && c[30] == crum && (i < 4 || c[38] == 0) && 
        (i < 4 || c[39] < 4) && c[58] != 16 &&
        c[31] < 4 && (dungeon != 2 || c[58] == 17) &&
        (i < 4 || (c[36] == 0 && c[13] > rnd(100)) ) ) {

        pursuit[2] = crum;
        xn = c[24];
        yn = c[25];
        d = dist(x, y, xn, yn);
        pursuit[0] = (pursuit[0] > d ? d : pursuit[0]);
        pursuit[1]++;
      } 
    }
  }

  check_curmon("switchrum after object loop");

  // if (player->current_room == 127) {
  if (player->current_room == ROOM_DUNGEON_SWITCH) {
    // Player has just entered from the world map. Ensure that police pursuit status is turned off.
    stormon();
    pursuit[0] = 0;
    pursuit[1] = 0;
    pursuit[2] = 0;

    // Then return 2 to trigger further behaviour
    return 2;
  }

  check_curmon("switchrum after stormon");

  if (fromout == 1 && player->current_room != crum) {
    p[4] = SPRITE_PLAYER_SMALL;
    player->sprite_id = SPRITE_PLAYER_SMALL;

    outside = 1;
    fromout = 0;
  }

  if (fromout == 2) {
    fromout = 1;
  }

  p[15] = 8;
  p[16] = 1;
  player->command = ACTION_WAIT;
  player->time_until_next_move = 1;

  x = p[24];
  y = p[25];

  check_curmon("switchrum pre-stink-lines");
  p[35] = 0;
  player->stink_lines = 0;
  check_curmon("switchrum post-stink-lines");

  mode = 0;

  // Init pan[12] to all zeroes
  for (i = 0; i < 12; i++) {
    pan[i] = 0;
  }

  for (i = 4; i < 12; i++) {
    if (curmon[i][30] != crum && (curmon[i][36] == 1 || curmon[i][31] == 6)) {
      pan[i - 1] = 1;
    }
  }

  if (crum != p[30] && crum != -1) {
    specbuf.wallfire_turns = 0;
    specbuf.wallfire_xy = 0;
    stormon();
  }

  if (pursuit[0] > 1) {
    pursuit[0] /= 2;
  }

  if (pursuit[1] == 0) {
    pursuit[0] = 0;
  }
  
  // Move to the new room
  oldrum = crum;
  crum = player->current_room;

  debug_printf("Moved to room %d\n", crum);

  // Crum 70 might be the endgame room
  if (crum == 70) {
    return 1;
  }

  // ROOM DRAW hopefully
  check_curmon("switchrum before rumdraw");
  rumdraw(pan);

  // Seems like this just draws room furniture
  i = 0;
  // ...if we changed rooms
  if (oldrum != crum) {
    // 1..13
    for (i = 1; i < 14; i++) {
      // This array is 19x9 or possibly 18x9
      object = &crumobj[i];

      // if (c[3] == oldrum) {
      if (object->target == oldrum) {
        
        // x = c[6];
        // y = c[7];
        x = object->x;
        y = object->y;

        p[24] = x;
        p[25] = y;
        player->x = x;
        player->y = y;

        /* must reveal hidden door */
        // if (c[8] == 0) { 
        if (object->visible == 0) { 
          // c[8] = 1;
          object->visible = 1;
          Vsync(); 

          blt(&bitmap[object->object_id], 16 * x, 16 * y);

          zline[x][y].visible_object = i;
        }
        break;
      }
    }
  }

  /* got into the room through a trap */
  if (oldrum == crum || i == 14) {
    x = player->x;
    y = player->y;

    if (i == 14) {
      pursuit[0] = 0;
      pursuit[1] = 0;
      pursuit[2] = 0;
    }
  }

  drawman(0, x, y);

  if (oldrum == crum) {
    for (i = 1; i < 12; i++) { 
      if (pan[i - 1] == 1) {
        curmon[i][36] = 1;
        new_curmon[i].flee = 1;
      }
    }
  }

  getmon(crum);

  if (mode) {
    dorep();
  }

  if (!outside) {
    if (fromout != 0) {  
      prnt(msg[crum]);
    } else {
      prnt(rummsg[crum + 80 * (dungeon - 1)]);
    }

    trigtrol(0);
  }

  // If the new room the player has moved into is lit
  if (new_rumdata[crum].is_lit) {
    
    // Search for a torch in curmon 0 to 3 (player characters)
    i = 0;
    for (j = 0; j < 4; j++) {
      c = curmon[j];
      curmon2_t *new_c = &new_curmon2[j];
      
      // Some odd calculations in here
      // if (c[41] > 0) { 
      if (new_c->player.lit_torch_turns > 0) { 
        // This means it was a lit torch
        i = 1;

        c[42] += 1; // Maybe this is the number of unlit torches
        c[41] = 0; // Now it's not a lit torch
        c[46] = 0;

        new_c->player.unlit_torches++;
        new_c->player.lit_torch_turns = 0;
        new_c->player.other_hand = 0;
      }
    }

    // Player was holding a lit torch when moving into a lit room
    if (i) {
      prnt("-> The lit torch is snuffed and put away.");
    }
  }

  debug_printf("< switchrum()\n");

  return 0;
}

void stormon()
{
  uint8_t *c;
  curmon_t *new_c;
  // monbuf_t *r = &monbuf[0];
  int i, j = 0;
  
  // Do all non-player monsters
  for (i = 4; i < 12; i++) {
    c = curmon[i];
    new_c = &new_curmon[i];

    // if (c[0] == 0 || c[30] != crum) {
    if (new_c->in_use == 0 || new_c->current_room != crum) {
      continue;
    }

    // while (r[j] != 0 && j < 320) {
    //   j += 4;
    // }
    while (monbuf[j].sprite_id != 0 && j < 79) {
      j++;
    }

    if (j >= 79) {
      break;
    }

    // if (c[4] > 115 && c[4] < 119) {
    if (new_c->sprite_id >= SPRITE_PEDESTRIAN_1 && new_c->sprite_id <= SPRITE_PEDESTRIAN_3) {
      c[4] = 110;
      new_c->sprite_id = SPRITE_DISCO_QUEEN; // why?
    }

    // r[j] = c[4];
    // *(r+j+1) = crum;
    // *(r+j+2) = c[1];
    // *(r+j+3) = 16*( c[25] ) + c[24];
    monbuf[j].sprite_id = new_c->sprite_id;
    monbuf[j].room_number = crum;
    monbuf[j].damage = new_c->damage;
    monbuf[j].position_xy = ENCODE_XY_POSITION(new_c->x, new_c->y);
  }
}

int getmon(int room)
{
  uint8_t *c;
  permon_t *p;
  // char *r = monbuf;
  int i, j, k, type, count = 0, x, y;

  check_curmon("getmon start");

  // for (i = 1; i < 320; i += 4) {
  for (i = 0; i < 79; i++) {
    // if (r[i + 1] == room) {
    if (monbuf[i].room_number == room) {
      for (j = 1; j < 26; j++) {
        // if (permon[j].sprite_id == r[i]) {
        if (permon[j].sprite_id == monbuf[i].sprite_id) {
          break;
        }
      }

      if (j == 26) {
        continue;
      }

      type = j;
      p = &permon[type];
      // x = r[i + 3] % 16;
      // y = r[i + 3] / 16;
      x = DECODE_X_POSITION(monbuf[i].position_xy);
      y = DECODE_Y_POSITION(monbuf[i].position_xy);

      // if (zline[x][y].monster != 0 || (x == curmon[0][24] && y == curmon[0][25])) {
      if (zline[x][y].monster != 0 || (x == player->x && y == player->y)) {
        continue;
      }

      // Do all non-player monsters
      for (j = 0; j < 8; j++) {
        c = curmon[j + 4];
        curmon_t *mon = &monsters[j];

        // if (c[0] == 0 || c[30] != room) {
        if (mon->in_use == 0 || mon->current_room != room) {

          // Clear all curmon data
          for (k = 0; k < 60; k++) {
            c[k] = 0;
          }
          // New way:
          memset(mon, 0, sizeof(curmon_t));
          
          // Copy curmon (monster instance) data from permon (monster type)
          // for (k = 0; k < 15; k++) {
          //   *(c+k) = *(p+k);
          // }
          c[0] = p->in_use;
          c[1] = p->damage;
          c[2] = p->max_health;
          c[3] = p->name_id;
          c[4] = p->sprite_id;
          c[5] = p->action_dest_x;
          c[6] = p->action_dest_y;
          c[7] = p->unknown7;
          c[8] = p->unknown8;
          c[9] = p->target_object;
          c[10] = p->unknown10;
          c[11] = p->speed;
          c[12] = p->armour;
          c[13] = p->intelligence;
          c[14] = p->spell_units;
          
          mon->in_use = p->in_use;
          mon->damage = p->damage;
          mon->max_health = p->max_health;
          mon->name_id = p->name_id;
          mon->sprite_id = p->sprite_id;
          mon->action_dest_x = p->action_dest_x;
          mon->action_dest_y = p->action_dest_y;
          mon->target2 = p->unknown7;
          mon->target_inventory = p->unknown8;
          mon->target_object = p->target_object;
          mon->spell_cast = p->unknown10;
          mon->speed = p->speed;
          mon->armour = p->armour;
          mon->intelligence = p->intelligence;
          mon->spell_units = p->spell_units;

          c[50] = p->physical_strength;
          c[45] = p->poison_mode;
          c[41] = p->attack_chance_all_out;
          c[42] = p->attack_chance_standard;
          c[43] = p->attack_chance_defensive;
          c[31] = p->intell_routine;
          c[44] = p->bane;
          c[46] = p->magic_mode;
          c[37] = p->magic_mode;
          c[58] = type;
          c[51] = c[14] / 3;

          mon->physical_strength = p->physical_strength;
          mon->poison_mode_2 = p->poison_mode;
          mon->attack_chance_all_out = p->attack_chance_all_out;
          mon->attack_chance_standard = p->attack_chance_standard;
          mon->attack_chance_defensive = p->attack_chance_defensive;
          mon->intelligence_routine = p->intell_routine;
          mon->bane = p->bane;
          mon->magic_mode_1 = p->magic_mode;
          mon->perception = p->magic_mode;
          mon->monster_type = type;
          mon->magic_level = mon->spell_units / 3;

          if (c[51] > 20) {
            c[54] = 1;
            mon->magic_immunity = 1;
          }

          c[24] = x;
          c[25] = y;
          c[30] = room;
          c[39] = j + 4;
          // c[1] = r[i + 2];
          c[1] = monbuf[i].damage;
          c[15] = 8;
          c[16] = 1;

          mon->x = x;
          mon->y = y;
          mon->current_room = room;
          mon->attack_target = j + 4; // monster index in array? what's the good of that
          mon->damage = monbuf[i].damage;
          mon->command = ACTION_WAIT;
          mon->time_until_next_move = 1;

          zline[x][y].monster = j + 4;
          count++;

          // if (r[i] == 110) {
          if (monbuf[i].sprite_id == SPRITE_DISCO_QUEEN) {
            // Pedestrian sprites
            int mod = rnd(3);
            c[4] = 116 + mod; 
            mon->sprite_id = SPRITE_PEDESTRIAN_1 + mod;
          }

          // if (c[31] < 4) {
          if (mon->intelligence_routine < 4) {
            mode = 1;
          }

          drawman(j + 4, x, y);

          // Clear out the monbuf[] entry
          // r[i] = *(r+i+1) = *(r+i+2) = *(r+i+3) = 0;
          monbuf[i].sprite_id = 0;
          monbuf[i].room_number = 0;
          monbuf[i].damage = 0;
          monbuf[i].position_xy = 0;

          break;
        }
      }
    } 
  }
  
  return count;
}
