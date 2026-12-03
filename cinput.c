#include "tos_compat.h"

#include "globals.h"
#include "gemdefs.h"
#include "caux.h"
#include "text.h"

#include "f5.h"

#include "debug.h"

int comwind(int pc);

// This runs at the start of your movement
void clrinp() {
  int i;
  debug_printf("> clrinp()\n");
  Vsync();
  // Clear to end of line from line 3 to 16, column 33.
  // That's 256,16 --> 319, 120
  for (i = 3; i < 17; i++) {
    vs_curaddress(handle, i, 33);
    v_eeol(handle);
  }
} 

int dotop(int pc)
{
  uint8_t *c = curmon[pc];
  player_t *new_c = &players[pc];
  char scratch[4], l = ' ';

  vs_curaddress(handle, 2, 33);
  v_eeol(handle);

  // H for Hit Points
  textsix(1, 260, 9, 1, "H");

  // sprintf(scratch, "%d", c[2] - c[1]);
  sprintf(scratch, "%d", new_c->max_health - new_c->damage);
  textsix(1, 269, 9, strlen(scratch), scratch);

  if (c[47] > 0) {
    // Poisoned
    sprintf(scratch, "%c", 'P');
  } else {
    // Good health
    sprintf(scratch, "%c", 'G');
  }
  textsix(1, 281, 9, 1, scratch);
  
  // S for Spell Units
  textsix(1, 290, 9, 1, "S");

  // sprintf(scratch,"%d", c[14]);
  sprintf(scratch,"%d", new_c->spell_units);
  textsix(1, 299, 9, strlen(scratch), scratch);
  
  // if (c[21] == 0) {
  if (new_c->magic_effect_time_remaining == 0) {
    sprintf(scratch, "%c", ' ');
  } else {
    // if (c[19] == 12) {
    if (new_c->magic_effect == MAGIC_EFFECT_ARMOUR) {
      l = 'A';
    }
    if (new_c->magic_effect == MAGIC_EFFECT_SPEED) {
      l = 'S';
    }
    if (new_c->magic_effect == MAGIC_EFFECT_VORPAL_BLADE) {
      l = 'V';
    }
    if (new_c->magic_effect == MAGIC_EFFECT_IMMUNITY) {
      l = 'I';
    }
  }

  sprintf(scratch, "%c", l);
  textsix(1, 315, 9, 1, scratch);

  return 1;
}

int input(int pc)
{
  int16_t x, y;
  int i, j, ret;
  uint8_t *c = curmon[pc];
  player_t *new_c = &players[pc];
  zline_t *z = NULL;
  char *w = get_name(pc);

  debug_printf("> input()\n");
  check_curmon("input()");
  
  // Only characters can be here
  // if (pc > 3) {
  if (IS_MONSTER(pc)) {
    return 0;
  }

  hold = usedline = 0;
  
com:
  // I hope I got these parentheses in the right groupings
  if (((pc == 0) && (c[15] == 1)) || ((pc < 4) && c[38] && (c[15] == 1)) ) {
    combat = comwind(pc);
  }

  if ((pc == 0 || (pc < 4 && c[38])) && combat) {
    debug_printf("< input() 1\n");
    return 1;
  }

top:
  Vsync();
  vbl_animation_off();
  header(w);
  dotop(pc);

  vs_curaddress(handle, 3, 33);
  v_rvon(handle);
  printf("        ");
  v_rvoff(handle);
  textsix(1, 272, 17, 6, "Action");
  for (i = 2; i < 15; i++) {
    textsix(1, 258, 9 + 8 * i, strlen(verblist[i - 2]), verblist[i - 2]);
  }
  vsf_interior(handle, 0);
  vsf_style(handle, 0);
  vsf_color(handle, 0);
  v_bar(handle, vxy);
  Vsync();

  c[31] = 0;
  new_c->intelligence_routine = 0;

  winker = pc + 1;
  vbl_animation_on();

  do {
    i = 0;
    sgetxy(&x, &y, 1, 3, 15, &ret);

    if (ret != 0) {
      ret -= 2;
    }

    if (ret == 0 || ret == 14) {
      // if ((c[24] == x && c[25] == y) || ret == 14) {
      if ((new_c->x == x && new_c->y == y) || ret == 14) {
        i = status(pc); /* if status returns a 0 it fixed the action */

        if (!i) {
          debug_printf("< input() 2\n");
          return 8;
        }

        goto top;
      }

      z = &zline[x][y];

      if (!lom(pc, x, y)) {
        i = 1;
      }

      j = crumobj[z->visible_object].object_id;

      // if ((j > 0 && j < 41) || (z->monster < 4 && pc > 0 && z->monster > 0) 
      //     || (z->unknown0 == 2 && z->monster == 0)) {
      if ((j > 0 && j < 41) || (z->monster < 4 && pc > 0 && z->monster > 0) 
          || (z->type == MAP_SQUARE_TYPE_2 && z->monster == 0)) {
        i = 1;
      }
    }
  } while (i == 1); 

  winker = 0;
  clrinp();

  if (pc != 0) {
    header(pname);
    dotop(0);
  }

  if (ret == 0) {
    if (z->monster != 0) {
      c[7] = z->monster;
      new_c->target = z->monster;

      if (z->monster > 3)  {
        combat = 1;
        if (pc == 0 || (pc < 4 && c[38])) {
          c[15] = 1;
          c[39] = c[7];
          new_c->command = ACTION_ATTACK;
          new_c->unknown39 = new_c->target;
          goto com;
        } else {
          debug_printf("< input() 3\n");
          return 1;
        }
      } else {
        if (pc == 0) {
          i = status(c[7]);
          if (!i) {
            curmon[c[7]][15] = 8;
            new_curmon[new_c->target].command = ACTION_WAIT;
          }
        } else {
          goto top;
        }

      }
    } else {
      c[26] = x;
      c[27] = y;
      new_c->dest_x = x;
      new_c->dest_y = y;

      debug_printf("< input() 4\n");
      return 4;
    }
  }


  if (ret == 13) {
    debug_printf("< input() = -1\n");
    return -1;
  }

  if (ret < 3) {
    return ret + 1;
    debug_printf("< input() = %d\n", ret + 1);
  }
  
  if (ret > 2) {
    return ret + 2;
    debug_printf("< input() = %d\n", ret + 2);
  }

  debug_printf("< input() = %d\n", 0);

  return 0;
}

// Combat Window
// pc is a character index, 0-3
int comwind(int pc)
{
  debug_printf("> comwind\n");
  uint8_t *c = curmon[pc];
  uint8_t *c1 = curmon[c[39]];
  player_t *new_c = &players[pc];
  // curmon_t *new_c1 = &new_curmon[new_c->unknown38[1]];

  char scratch[3];
  char *w = get_name(pc);
  int16_t x, y;
  int i, j, ret;

  if (!c[39] || c1[0] == 0 || c1[30] != crum || !adjac(pc, c1[24], c1[25])) {
    c[34] = 0;
    c[39] = 0;
    c[7] = 0;

    new_c->unknown34 = 0;
    new_c->unknown39 = 0;
    new_c->target = 0;

    clrinp();
    return ERR_FAILURE;
  }

  clrinp();
  Vsync();
  vbl_animation_off();
  v_rvon(handle);

  for (i = 1; i < 5; i++) {
    vs_curaddress(handle, i, 33);
    printf("         ");
  }

  vs_curaddress(handle, 8, 33);
  printf("        ");
  textsix(1, 260, 57, 8, "Options:");
  v_rvoff(handle);
  textsix(1, 260, 1, strlen(w), w);
  sprintf(scratch,"%d", c[2] - c[1]);
  textsix(1, 280, 9, strlen(scratch), scratch);
  
  if (c[47] == 0) {
    sprintf(scratch, "%c", 'G');
  } else {
    sprintf(scratch, "%c", 'P');
  }

  textsix(1, 294, 9, 1, scratch);
  textsix(1, 260, 17, strlen(obj[c[45]]), obj[c[45]]);
  
  if (c[34] < -1 || c[34] > 1) {
    c[34] = 0;
    new_c->unknown34 = 0;
  }

  if (c[34] == 1) {
    textsix(1, 260, 25, 3, "Hit");
  }

  if (c[34] == -1) {
    textsix(1, 260, 25, 4, "Miss");
  }

  if (c[34] == 0) {
    textsix(1, 260, 25, 4, " -- ");
  }

  textsix(1, 260, 33, strlen(name[c1[3]]), name[c1[3]]);

  i = (c1[1] * 4) / (c1[2]);

  if (c1[36] == 1 && c1[1] < c1[2]) {
    i = 5;
  }

  textsix(1, 260, 41, strlen(wordmod[i]), wordmod[i]);

  i = c1[40];
  j = c1[58];

  if (c1[39] != pc) {
    i = 0;
  }

  // Display the attack option
  char *attack_name = NULL;
  switch (i) {
    //case 0:
    //  attack_name = att[j].unused; // blank string. Maybe it just means "no attack"
    //  break;
    case 1:
      attack_name = att[j].allout;
      break;
    case 2:
      attack_name = att[j].standard;
      break;
    case 3:
      attack_name = att[j].defensive;
  }

  if (attack_name) {
    textsix(1, 260, 49, strlen(attack_name), attack_name);
  }

  if (i == 4) {
    textsix(1, 260, 49, 10, "Cast spell");
  }
  
  for (i = 0; i < 4; i++) {
    textsix(1, 260, 65 + 8 * i, strlen(posture[i]), posture[i]);
  }

  winker = 1;
  vbl_animation_on();
  sgetxy(&x, &y, 1, 8, 11, &ret);
  clrinp();

  // 11 is "Fall back", 12 is space bar
  if (ret == 11 || ret == 12) {
    c[40] = 0;
    c[39] = 0;
    c[34] = 0;

    new_c->combat_stance = ATTACK_NONE;
    new_c->unknown39 = 0;
    new_c->unknown34 = 0;

    return ERR_FAILURE;
  }

  if (ret == 0) {
    if (zline[x][y].monster == c[39]) { 
      c[40] = 2;
      new_c->combat_stance = ATTACK_STANDARD;
      return 1;
    } else {
      c[34] = 0;
      c[39] = 0;
      c[40] = 0;
      new_c->unknown34 = 0;
      new_c->unknown39 = 0;
      new_c->combat_stance = ATTACK_NONE;

      return ERR_FAILURE;
    }
  } else {
    ret -= 7;
  }

  debug_printf(">>> from comwind, unknown40 was set to %d!\n", ret);
  // 1 = All out
  // 2 = Standard
  // 3 = defensive
  c[40] = ret;
  new_c->combat_stance = ret;

  check_curmon("comwind");

  return ERR_SUCCESS;
}

