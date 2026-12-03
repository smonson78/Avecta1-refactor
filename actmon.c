#include <stdint.h>
#include <libc.h>

#include "globals.h"
#include "dorep.h"
#include "rumdraw.h"
#include "torches.h"
#include "caux.h"
#include "curmon.h"

#include "debug.h"

#include "tos_compat.h"

/****************************************************************************/
/* ACTMON(TYPE,NUMBER,X,Y) activates the number of type monsters around and */
/* including the position x,y.                                              */
/****************************************************************************/

// Negative TYPE means ressurect this monster from a dead body

// Type can be 1-8 (random), taken from rumdata.room_monster_type, or -3, -2, -1, 2, 5, 11, 19, 25 

int activate_monsters(int type, int nm, int x, int y)
{
  uint8_t *c;
  zline_t *z;
  curmon_t *new_c;
  player_t *pc;
  permon_t *p;
  int adder, i, j = 0, k, l;

  debug_printf("> activate_monsters(%d, %d, %d, %d)\n", type, nm, x, y);

  check_curmon("activate_monsters start");

  // Negative numbers seen in the code: -1, -2, -3
  // ...if "type" is negative it will resurrect a player character.
  if (type < 0) {
    type = abs(type);

    // Zero out the whole curmon structure:
    c = curmon[type];
    for (i = 0; i < 60; i++) {
      c[i] = 0;
    }

    // The new way:
    pc = &players[type];
    memset(pc, 0, sizeof(curmon_t));

    // The range of type here is -3 to -1 therefore the result will be permon[4] to permon[6]
    // 4 - dog
    // 5 - goblin
    // 6 - bat
    p = &permon[type + 7];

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

    c[50] = p->physical_strength;
    c[42] = 10;
    c[32] = p->good_hand;
    c[45] = p->good_hand;

    // These offsets don't agree with the later ones (41, 42, 43)
    c[46] = p->magic_level;
    c[37] = p->perception;
    c[51] = p->magic_level;

    c[24] = x;
    c[25] = y;
    c[15] = 8;
    c[16] = 1;
    c[30] = crum;
    // c[39] = i; // seems like this will always be 60 due to the loop above
    c[39] = 60; // seems like this will always be 60 due to the loop above

    pc->in_use = p->in_use;
    pc->damage = p->damage;
    pc->max_health = p->max_health;
    pc->name_id = p->name_id;
    pc->sprite_id = p->sprite_id;
    pc->action_dest_x = p->action_dest_x;
    pc->action_dest_y = p->action_dest_y;
    pc->target = p->unknown7;
    pc->target_inventory = p->unknown8;
    pc->target_object = p->target_object;
    pc->spell_cast = p->unknown10;
    pc->speed = p->speed;
    pc->armour = p->armour;
    pc->intelligence = p->intelligence;
    pc->spell_units = p->spell_units;

    pc->command = ACTION_WAIT;
    pc->time_until_next_move = 1;

    pc->x = x;
    pc->y = y;
    pc->current_room = crum;
    pc->poison_mode_1 = p->poison_mode;
    // pc->unknown39 = i; // always 60 I think
    pc->unknown39 = 60; // always 60 I think
    pc->unlit_torches = 10;
    pc->good_hand = p->good_hand;
    pc->other_hand = p->other_hand;
    pc->perception = p->perception;
    pc->magic_level = p->magic_level;

    pc->physical_strength = p->physical_strength;

    check_curmon("activate_monsters 1");

    zline[x][y].monster = type;
    drawman(type, x, y);

    return 1;
  }

  p = &permon[type];

  // Do this loop for 8 monsters with index 4 to 11
  debug_printf("-- Spawning new monsters [0..8] in room of type %d\n", type);
  for (i = 0; i < 8; i++) {
    c = curmon[i + 4];
    new_c = &monsters[i];

    adder = 0;

    // if (c[0] == 0 || c[30] != crum) {
    if (new_c->in_use == 0 || new_c->current_room != crum) {
      z = &zline[x][y];
      // if (z->type == 1 && (z->visible == 0 || crumobj[z->visible].object_id > OBJECT_DEAD_EIRIK) && z->monster == 0 && 
      if (z->type == MAP_SQUARE_TYPE_1 
        && (z->visible_object == 0 || crumobj[z->visible_object].object_id > OBJECT_DEAD_EIRIK) 
        && z->monster == 0 && 
        // (curmon[0][24] != x || curmon[0][25] != y) ) { 
        (player->x != x || player->y != y)) { 

        zline[x][y].monster = i + 4;   /* then square is available */

        c[24] = x;
        c[25] = y;
        new_c->x = x;
        new_c->y = y;
        
        adder = 1;
      } else { /* must root for adjacent square to dump monster into */
        k = -2;
        l = -1;

        do {
          k++;

          if (k == 2) {
            k = -2;
            l++;
          }

          z = &zline[x + k][y + l];

          // if (k == -2 || z->type != 1 || z->monster != 0 || (player->x == (x + k) && 
          if (k == -2 || z->type != MAP_SQUARE_TYPE_1 || z->monster != 0 || (player->x == (x + k) && 
            player->y == (y + l)) || 
            (z->visible_object > 0 && crumobj[z->visible_object].object_id < OBJECT_BROADSWORD) ) {
            /* if it doesn't continue then square available */
            continue;  
          } else {
            z->monster = i + 4;
            
            c[24] = x + k;
            c[25] = y + l;
            new_c->x = x + k;
            new_c->y = y + l;

            adder = 1;
            break;
          }
        } while (l != 1 || k != 1);
      }   
    }
    
    // Do we have somewhere to place this monster, or not
    if (adder == 0) {
      // Apparently we don't.
      continue;
    }

    j++;
    
    // Clear out monster instance apart from 24 and 25 (x and y)
    for (k = 0; k < 60; k++) { 
      if (k == 24 || k == 25) {
        continue;
      }

      c[k] = 0;
    }

    // Same for new_curmon:
    int temp_x = new_c->x;
    int temp_y = new_c->y;
    memset(new_c, 0, sizeof(curmon_t));
    new_c->x = temp_x;
    new_c->y = temp_y;

    // Now copy monster type to monster instance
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
    c[50] = p->physical_strength;   /* physical strength */
    c[45] = p->poison_mode;   /* poison mode */
    c[41] = p->attack_chance_all_out;   /* base chance #1 attack */
    c[42] = p->attack_chance_standard;   /* base chance #2 */
    c[43] = p->attack_chance_defensive;   /* base chance #3 */
    c[31] = p->intell_routine;   /* intell routine */
    c[44] = p->bane;   /* bane */
    
    c[46] = p->magic_mode;   /* magic mode, can be hit by magic? */
    c[54] = p->magic_mode;

    c[58] = type;    /* record type of monster */
    c[51] = c[14] / 3;  /* magic level is one-third of spelunits */
    
    if (c[51] > 20) {
      c[54] = 1;     /* then he is immune to magic as in p.magic_mode */
    }

    c[15] = 8;       /* installed with a wait */
    c[16] = 1;
    c[30] = crum;
    c[39] = i + 4;
    int randomness = rnd(3);
    if (type == 18) {
      c[4] = 116 + randomness;
    }

    // ...same again, but for new_curmon
    new_c->in_use = p->in_use;
    new_c->damage = p->damage;
    new_c->max_health = p->max_health;
    new_c->name_id = p->name_id;
    new_c->sprite_id = p->sprite_id;
    new_c->action_dest_x = p->action_dest_x;
    new_c->action_dest_y = p->action_dest_y;
    new_c->target2 = p->unknown7;
    new_c->target_inventory = p->unknown8;
    new_c->target_object = p->target_object;
    new_c->spell_cast = p->unknown10;
    new_c->speed = p->speed;
    new_c->armour = p->armour;
    new_c->intelligence = p->intelligence;
    new_c->spell_units = p->spell_units;    

    new_c->intelligence_routine = p->intell_routine;   /* intell routine */

    new_c->physical_strength = p->physical_strength;   /* physical strength */
    new_c->poison_mode_2 = p->poison_mode;   /* poison mode */
    new_c->attack_chance_all_out = p->attack_chance_all_out;   /* base chance #1 attack */
    new_c->attack_chance_standard = p->attack_chance_standard;   /* base chance #2 */
    new_c->attack_chance_defensive = p->attack_chance_defensive;   /* base chance #3 */
    new_c->bane = p->bane;   /* bane */
    
    new_c->magic_mode_1 = p->magic_mode;   /* magic mode, can be hit by magic? */
    new_c->magic_immunity = p->magic_mode;

    new_c->monster_type = type;    /* record type of monster */
    new_c->magic_level = new_c->spell_units / 3;  /* magic level is one-third of spelunits */
    
    if (new_c->magic_level > 20) {
      // The comment below shows that original author Mark did have some way of keeping track
      // of the names of all of these offsets!
      new_c->magic_immunity = 1;     /* then he is immune to magic as in p.magic_mode */
    }

    new_c->command = ACTION_WAIT;       /* installed with a wait */
    new_c->time_until_next_move = 1;
    new_c->current_room = crum;
    new_c->attack_target = i + 4; // targets themselves I think. Probably doesn't do anything.

    // Pedestrian?
    if (type == 18) {
      new_c->sprite_id = SPRITE_PEDESTRIAN_1 + randomness;
    }    

    // drawman(i + 4, c[24], c[25]);
    drawman(i + 4, new_c->x, new_c->y);

    // Go toward the player
    // Old curmon
    c[26] = curmon[0][24];
    c[27] = curmon[0][25];
    // new_curmon
    new_c->dest_x = player->x;
    new_c->dest_y = player->y;
    
    if (j == nm) {
      break;
    }
  }

  // c[31] is intelligence_routine
  // if (j > 0 && c[31] < 4) {
  if (j > 0 && new_c->intelligence_routine < 4) {
    mode = 1;
    dorep();
  } else {
    mode = 0;
  }

  check_curmon("activate_monsters 2");

  // If only one monster/player spawned:
  if (nm == 1) {
    if (i + 4 > 0) {
      // I don't think it's possible for i to be less than 4 here (or i + 4 in the new version)
      debug_printf("< activate_monsters() returning %d\n", i + 4);
      return i + 4;
    } else {
      debug_printf("< activate_monsters() returning -1\n");
      return -1;
    }
  }
  
  return j;
}
       
