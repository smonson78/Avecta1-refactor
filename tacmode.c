#include "gemdefs.h"

#include "globals.h"
#include "startaux.h"
#include "cinput.h"
#include "intell.h"
#include "trigtrol.h"
#include "dorep.h"
#include "words.h"
#include "start.h"
#include "actmon.h"
#include "caux.h"
#include "torches.h"
#include "timetrol.h"

#include "debug.h"
#include "tos_compat.h"

// bit = sprite ID
int xmon(int room, int bit, int x, int y)
{
  // char *r = monbuf;
  // int j, i = 1;
  
  // if (bit < 119 && bit > 115) {
  if (bit <= SPRITE_PEDESTRIAN_3 && bit >= SPRITE_PEDESTRIAN_1) {
    // bit = 110;
    bit = SPRITE_DISCO_QUEEN;
  }

  // i starts at 1 and continues 4 at a time until reaching 317.
  // monbuf is 320 bytes or 0..319.
  // The i + 3 accesses will cause a read of monbuf[320] which is out of range.

  // Therefore we must limit monbuf to 4 less which is 316. (one initial byte, plus 
  // 79 four-byte structures which is 317 bytes). i will now start at 1 and end at
  // 313. 313 + 3 gives us 316, and there are 3 wasted bytes at the end.

  // while (( r[i] != bit || r[i + 1] != room || r[i + 3] % 16 != x || 
  //   (*(r+i+3))/16 != y ) && i < 320) {
  //   i += 4;
  // }
  // while (
  //   (
  //     monbuf[i] != bit 
  //     || monbuf[i + 1] != room 
  //     || monbuf[i + 3] % 16 != x 
  //     || monbuf[i + 3] / 16 != y
  //   //) && i < 320) {
  //   ) && i < 316) {
  //   i += 4;
  // }
  // Search for the monbuf indicated by bit (sprite), x, and y in monbuf
  monbuf_t *m;
  int i;
  // for (i = 0; i < 79; i++) {
  for (i = 0; i < sizeof(monbuf) / sizeof(monbuf_t); i++) {
    m = &monbuf[i];
    // if (m->sprite_id == bit && m->room_number == room && m->unknown3 % 16 == x && m->unknown3 / 16 == y) {
    if (m->sprite_id == bit && m->room_number == room 
      && DECODE_X_POSITION(m->position_xy) == x && DECODE_Y_POSITION(m->position_xy) == y) {
      break;
    }
  }

  // if (i >= 79) {
  if (i >= sizeof(monbuf) / sizeof(monbuf_t)) {
    // Didn't find it!
    return ERR_FAILURE;
  }

  // Zero out the four bytes from monbuf[i] to monbuf[i + 3]
  // for (j = i; j < i + 4 ; j++) {
  //   monbuf[j] = 0;
  // }
  m->sprite_id = 0;
  m->room_number = 0;
  m->damage = 0;
  m->position_xy = 0;
  
  return ERR_SUCCESS;
}

/*****************************************************************************/
/* TACMODE runs the tactical mode of the game, and continues until the hero  */
/* is victorious or leaves the room, or everyone is dead.  It returns the    */
/* following code: 0 = no one in the room (so hero is gone and maybe dead),  */
/* 1 = hero is sole possessor of room, -1 = monsters in sole possession of   */
/* room, -2 = hero has called an interrupt to play.                          */
/*****************************************************************************/
int tacmode() {
  int flag, i, k, n, p, timer = 0, x, y;
  int actlist[13];
  uint8_t *c;
  // uint8_t *o;
  room_object_t *object;
  curmon_t *new_c;

  debug_printf("> tacmode()\n");
  
  do {
    check_curmon("tacmode loop");

    // Clear these arrays
    // for (i = 0; i < 13; i++) {
    //   grflist[i] = 0;
    //   actlist[i] = 0;
    // }
    memset(grflist, 0, sizeof(grflist));
    memset(actlist, 0, sizeof(grflist));

    // Player is dead
    // if (curmon[0][0] == 0) {
    if (player->in_use == 0) {
      return -1;
    }

    // Player has left the room
    // if (curmon[0][30] != crum) {
    if (player->current_room != crum) {
      return ERR_FAILURE;
    }

    if (timer % 5 == 0) {
      debug_printf("timer mod 5 check\n");
      timetrol();

      if (pursuit[0] != 0) {
        pursuit[0]--;
        flag = 0;

        if (pursuit[0] == 0 && (mode == 0 || pursuit[1] != 0) ) {

          // All creatures except the player
          for (i = 1; i < 12; i++) {
            c = curmon[i];
            new_c = &new_curmon[i];

            // if (c[0] == 0 || c[30] != pursuit[2] || flag > 0 || c[31] > 3) {
            if (new_c->in_use == 0 || new_c->current_room != pursuit[2] || flag > 0 || new_c->intelligence_routine > 3) {
              continue;
            }

            // For each object in the room
            for (int j = 0; j < 14; j++) {
              
              object = &crumobj[j];
              if (object->object_id == 0 || flag > 0) {
                continue;
              }

              // if (o[3] == pursuit[2]) {
              if (object->target == pursuit[2]) {
                // x = o[6];
                // y = o[7];
                x = object->x;
                y = object->y;

                // if (zline[x][y][2] != 0 || (curmon[0][24] == x && curmon[0][25] == y)) {
                if (zline[x][y].monster != 0 || (player->x == x && player->y == y)) {
                  pursuit[0] += 2;
                  flag = 2;
                  break;
                }

                zline[x][y].monster = i; 
                // xmon(c[30], c[4], c[24], c[25]);
                xmon(new_c->current_room, new_c->sprite_id, new_c->x, new_c->y);
                c[24] = x;
                c[25] = y;
                c[16] = 1;
                c[15] = 8;
                c[26] = curmon[0][24];
                c[27] = curmon[0][25];
                c[30] = crum;

                new_c->x = x;
                new_c->y = y;
                new_c->time_until_next_move = 1;
                new_c->command = ACTION_WAIT;
                new_c->dest_x = player->x;
                new_c->dest_y = player->y;
                new_c->current_room = crum;                

                drawman(i, x, y);
                dorep();

                // if (i > 3 && c[31] < 4) {
                if (IS_MONSTER(i) && new_c->intelligence_routine < 4) {
                  mode = 1;
                }

                flag = 1;
                pursuit[1]--;
                
                if (pursuit[1] > 0) {
                  pursuit[0] += 2;
                } else {
                  // Turn OFF police pursuit
                  pursuit[0] = 0;
                  pursuit[1] = 0;
                  pursuit[2] = 0;
                }
              } 
            }
          }

          if (i == 12 && flag == 0) {
            for (i = 0; i < 3; i++) {
              // Turn OFF police pursuit
              pursuit[i] = 0;
            }
          }
        }
      }

      // Bring the cops in after you've broken the law. 15% chance.
      if (police && rnd(100) < 15) {

        for (i = 1; i < 17; i++) {
          object = &crumobj[i];
          if (object->target != 0) {
            break;
          }
        }

        if (i < 17 && activate_monsters(17, 4, object->x, object->y) > 0) {
          prnt("-> The guards are pursuing!");
          mode = 1;
        }
      }

      // o = rumdata[crum];
      room_data_t *new_o = &new_rumdata[crum];

      // Bring in some new monsters
      if (mode == 0 && rnd(100) < new_o->room_monsters_chance) {
        check_curmon("before creating monsters");

        //activate_monsters(o[22], o[23], o[24], o[25]);
        activate_monsters(new_o->room_monster_type, new_o->room_monster_nm, 
          new_o->room_monster_x, new_o->room_monster_y);

        // check_curmon("after creating monsters");
        
        //if (o[29] != 0) {
        if (new_o->room_unknown_5 != 0) {
          // Flavour text for room.
          prnt(msg[new_o->room_unknown_5 + 80 * dungeon]);
        }
        
        //if (mode && permon[o[22]].intell_routine < 4 && (dungeon != 2 || crum != 31)) {
        if (mode 
          && permon[new_o->room_monster_type].intell_routine < 4 
          && (dungeon != 2 || crum != 31)) {
          prnt("      ***  A MELEE BEGINS!  ***");
        }
        
        // Old
        // o[26] = o[27];
        // New
        new_o->room_monsters_chance = new_o->room_shopkeeper_id;
        //check_rumdata("tacmode");
      }
    }

    monster = 0;

    // All players and monsters
    for (i = 0; i < 12; i++) {
      c = curmon[i];
      new_c = &new_curmon[i];

      // if (c[0] == 1 && c[30] == crum) {
      if (new_c->in_use == 1 && new_c->current_room == crum) {
        
        // If a monster:
        //if (i > 3 && c[31] < 4) {
        if (IS_MONSTER(i) && new_c->intelligence_routine < 4) {
          monster++;
          //if (c[38] == 0) {
          if (new_c->controlled == 0) {
            monster++;
          }
        }

        grflist[0]++;
        grflist[grflist[0]] = i;

        c[16] -= 1;
        new_c->time_until_next_move--;

        // This player or monster will move, so add them to the activity list
        // if (c[16] == 0) {
        if (new_c->time_until_next_move == 0) {
          actlist[0] += 1;
          actlist[actlist[0]] = i;
        }
      }
    }

    // check_curmon("tacmode loop position 1");

    // Only 1 monster in the room at most
    // if (mode == 1 && monster < 2 && curmon[0][0] == 1 && curmon[0][30] == crum) { 
    if (mode == 1 && monster < 2 && player->in_use == 1 && player->current_room == crum) { 
      mode = 0;
      undorep();
    }

    // check_curmon("tacmode loop position 2");

    // if (monster > 1 && curmon[0][0] == 1 && curmon[0][30] == crum) {
    if (monster > 1 && player->in_use == 1 && player->current_room == crum) {
      mode = 1;
    }

    // check_curmon("tacmode loop position 2.1");

    timer++;

    // if (actlist[0] == 0 || !curmon[0][0]) {
    if (actlist[0] == 0 || !player->in_use) {
      continue;
    }

    // check_curmon("tacmode loop position 2.2");

    // Make everyone who is going to move this turn take their move
    for (i = 1; i <= actlist[0]; i++) {
      // check_curmon("tacmode loop position 2.3");

      n = actlist[i];
      c = curmon[n];
      new_c = &new_curmon[n];

      // check_curmon("tacmode loop position 2.4");

      // If character is in use and in the current room, they will do the action that they planned to do now.
      //if (c[0] && c[30] == crum) {
      int j = ACTION_RESULT_INCOMPLETE;
      if (new_c->in_use && new_c->current_room == crum) {
        debug_printf("...calling outverb %d\n", new_c->command);
        // j = (*outverb[c[15]])(n);
        j = (*outverb[new_c->command - 1])(n);

        // outverb() will normally return a 1.
      }

      // check_curmon("tacmode loop position 2.5");

      // Get a keyboard command from the keyboard and check if it's a space character
      // n == 1 means it might be Eirik?
      // if ((n == 0 || (n == 1 && c[38])) && j == 0 && (p = Bconstat(2)) != 0) {
      if ((IS_PLAYER(n) || (IS_CHARACTER(n) && new_c->controlled)) && j == ACTION_RESULT_INCOMPLETE) {

        // Check if a key has been pressed
        p = Bconstat(2);
        if (p != 0) {
          // Read the keyboard and check if it was a space character
          p = Bconin(2) & 0xff;
          if (p == ' ') {
            // If it's a space character, we immediately stop whatever command is in progress for this character/monster.
            c[16] = 0;
            new_c->time_until_next_move = 0;
            j = ACTION_RESULT_COMPLETED;
          }
        }
      }

      // check_curmon("tacmode loop position 2.6");

      // if (c[15] != 8 || !outside) {
      if (new_c->command != ACTION_WAIT || !outside) {
        trigtrol(n);
      }

      // check_curmon("tacmode loop position 3");

      // if (curmon[0][0] == 0) {
      if (!player->in_use) {
        debug_printf("...player is dead, leaving tacmode()\n");
        return -1;
      }

      // if (curmon[0][30] != crum) {
      if (player->current_room != crum) {
        debug_printf("...player has left current room, leaving tacmode()\n");
        return ERR_FAILURE;
      }

      // if (j == -1 && n == 0) {
      if (j == ACTION_RESULT_INTERRUPTED && IS_PLAYER(n)) {
        return ERR_FAILURE;
      }

      // if (n > 3 || (n < 4 && n > 0 && c[38] == 0)) {
      if (IS_MONSTER(n) || (IS_CHARACTER(n) && !IS_PLAYER(n) && new_c->controlled == 0)) {
        intell(n);
        check_curmon("tacmode loop after intell()");
      } else {
        // if (c[16] == 0) {
        if (new_c->time_until_next_move == 0) {
          
          // Assume we're going to only do one pass. But then we'll go through again if something sets
          // this to zero.
          int exit_loop;

          do {
            // check_curmon("tacmode c[16] do-loop");
            // l = 1;
            exit_loop = ACTION_COMMAND_ACCEPTED;

            if (j == 1) {
              // Decide what to do on the next move
              k = input(n); 

              // check_curmon("tacmode c[16] do-loop after input()");
              
              if (k == 1 && !combat) {
                // l = 0;
                exit_loop = ACTION_COMMAND_CANCELLED;
                continue;
              }

              debug_printf("=== position 1, k is %d, exit_loop is %d\n", k, exit_loop);

              if (k == -1) {
                if ((k = error(ERROR_ABORT_QUIT_FILE)) > 1) {
                  if (k == RESPONSE_QUIT) {
                    return -2;
                  }

                  if (k == RESPONSE_FILE && !outside && !fromout) {
                    k = error(ERROR_STOP_SAVE_LOAD);

                    if (k == 0 || k == RESPONSE_STOP) {
                      // l = 0;
                      exit_loop = ACTION_COMMAND_CANCELLED;
                    }

                    if (k == RESPONSE_SAVE) {
                      return -4;
                    }

                    if (k == RESPONSE_LOAD) {
                      return -5;
                    }
                  } else {
                    // Abort
                    // l = 0;
                    exit_loop = ACTION_COMMAND_CANCELLED;
                  }
                } else {
                  // Abort
                  // l = 0;
                  exit_loop = ACTION_COMMAND_CANCELLED;
                }
              }

              // if (l == 1) {
              if (exit_loop == 1) {
                // debug_printf("...calling inverb %d\n", k - 1);
                // l = (*inverb[k - 1])(n);
                exit_loop = (*inverb[k - 1])(n);

                // inverb would normally return 1.
                // but move_out() will return a 0 if there are further moves coming - so the game loops
                // until reaching the destination, unless blocked.
              }

              // Only f9 (exit_out) can cause this scenario
              if (exit_loop == -1) {
                return ACTION_COMMAND_ABORT;
              }
            }
          } while (!exit_loop);
        }

        check_curmon("tacmode loop position 4");
      }
    }
  } while (1);   
}