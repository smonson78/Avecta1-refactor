#include "tos_compat.h"

/******************************************************************************/
/* I2() initializes the use of magic.                                         */
/******************************************************************************/

#include <xbios.h>

#include "globals.h"
#include "gemdefs.h"

#include "words.h"
#include "startaux.h"
#include "caux.h"
#include "trapaux.h"
#include "blt.h"
#include "storsc.h"
#include "torches.h"
#include "actmon.h"
#include "damage.h"
#include "explode.h"
#include "fireball.h"
#include "start.h"
#include "dorep.h"
#include "text.h"
#include "cinput.h"
#include "curmon.h"

#include "f5.h"
#include "f6.h"
#include "f10.h"

#include "debug.h"

int savthrow(int npc, int mag);

int cast_in(int pc)
{
  int16_t status, x, y;
  int i, j, k, numb, ret;
  uint8_t *c = curmon[pc];
  player_t *new_c = &players[pc];
  zline_t *z;
  char scratch[3];
  char *w = get_name(pc);

  debug_printf("> cast (in)\n");

  if (outside) {
    return 0;
  }

  // if (c[14] <= 0) {
  if (new_c->spell_units <= 0) {
    error(ERROR_INSUFFICIENT_SPELL_UNITS);
    return 0;
  }

  top(1);
  clrinp();
  
  do {
    vq_mouse(handle, &status, &x, &y);
  } while (status != 0);

  Vsync();
  vbl_animation_off();
  undorep();

  // Display spell names list
  for (i = 0; i < 25; i++) {
    textsix(1, 258, 1 + 8 * i, strlen(spell[i]), spell[i]);
    
    // Spell units. Always 1/5th of the spell index plus one
    if (i != 24) {
      sprintf(scratch, "%d", 1 + (i / 5));
      textsix(1, 314, 1 + 8 * i, 1, scratch);
    }
  }

  Vsync();
  vbl_animation_on();
  sgetxy(&x, &y, 2, 0, 24, &numb);
  top(1);
  Vsync();
  clrinp();
  Vsync();
  undorep();

  if (mode) {
    dorep();
  }

  // Cancel.
  if (numb == 24) {
    return 0;
  }

  // if ((numb - 1) / 5 > (c[51] + 1)/2) {
  if (numb / 5 > (new_c->magic_level + 1) / 2) {
    error(ERROR_INSUFFICIENT_MAGIC_ABILITY);
    return 0;
  }

  // if (1 + (numb-1)/5 > c[14]) {
  if (1 + (numb) / 5 > new_c->spell_units) {
    error(ERROR_INSUFFICIENT_SPELL_UNITS);
    return 0;
  }

  i = spelinfo[numb][1];

  if (i > 0) {
    domsg(i);
    header(w);
    winker = pc + 1;
    sgetxy(&x, &y, 0, 0, 0, &ret);
    undomsg();
    winker = 0;
    
    if (!los(pc, x, y)) {
      error(ERROR_NO_LINE_OF_SIGHT);
      return 0;
    }

    z = &zline[x][y];
    j = spelinfo[numb][0];

    if (j == 1 && z->monster == 0 ) {
      error(ERROR_NO_CHARACTER);
      return 0;
    }

    if (j == 2 && z->visible_object == 0) {
      error(ERROR_NO_OBJECT);
      return 0;
    }

    // if (j == 3 && (z[2] == 0 && (x != c[24] || y != c[25]) ) ) {
    if (j == 3 && (z->monster == 0 && (x != new_c->x || y != new_c->y) )) {
      error(ERROR_NO_CHARACTER);
      return 0;
    }

    c[9] = z->visible_object;
    c[8] = 0;
    c[7] = z->monster;
    c[5] = x;
    c[6] = y;

    new_c->target_object = z->visible_object;
    new_c->target_inventory = 0;
    new_c->target = z->monster;
    new_c->action_dest_x = x;
    new_c->action_dest_y = y;
  }

  // 1-based index
  numb++;

  // Teleport
  if (numb == SPELL_TELEPORT) {
    k = 0;
    // Could be "left hand", "right hand"?
    // if (c[45] == 80 || c[46] == 80) {
    if (new_c->good_hand == 80 || new_c->other_hand == OBJECT_SEEKSHARD) {
      k = 1;
    }

    // Search inventory for an 80
    for (j = 1; j < invnpc[pc][0]; j++) {
      if (invnpc[pc][j] == OBJECT_SEEKSHARD) {
        k = 1;
        break;
      }
    }

    if (k == 0) {
      prnt("-> %s does not have a seekshard to trigger the teleport spell!", w);
      return 0;
    }
  }

  if (numb == SPELL_BLINK) { /* asshole wants to blink */
    domsg(TARGET_PLACE);
    header(w);
    winker = pc + 1;
    sgetxy(&x, &y, 0, 0, 0, &ret);
    winker = 0;
    undomsg();
    
    // if (!los(pc, x, y) || zline[x][y].unknown0 != 1) {
    if (!los(pc, x, y) || zline[x][y].type != MAP_SQUARE_TYPE_1) {
      error(ERROR_NO_LINE_OF_SIGHT);
      return 0;
    }

    // if (zline[x][y][1] != 0 && crumobj[zline[x][y][1]][0] < 41) {
    if (zline[x][y].visible_object != 0 && crumobj[zline[x][y].visible_object].object_id < OBJECT_BROADSWORD) {
      error(ERROR_PATH_BLOCKED);
      return 0;
    }

    c[26] = x;
    c[27] = y;
    new_c->dest_x = x;
    new_c->dest_y = y;
  }

  c[10] = numb;
  c[15] = 2;
  c[16] = spelinfo[numb - 1][2];
  c[14] -= 1 + (numb - 1) / 5;

  new_c->spell_cast = numb;
  new_c->command = ACTION_CAST;
  new_c->time_until_next_move = spelinfo[numb - 1][2];
  new_c->spell_units -= 1 + (numb - 1) / 5;
  
  debug_printf("< cast_in()\n");
  check_curmon("end of cast_in()");
  return 1;
}  

void losespel(int pc)
{
  uint8_t *c = curmon[pc];
  player_t *new_c = &players[pc];
  char *w = get_name(pc);
  char *n = (IS_CHARACTER(pc) ? rummsg[0] : msg[0]);

  // if (c[21] != 0) {
  if (new_c->magic_effect_time_remaining != 0) {
    prnt("-> The original spell on %s%s was lost!", n, w);
    // WTF
    //*(c + c[19]) = c[20];
    // FIXME This can't be easily ported to new_curmon. First we need to work what it does.
    c[c[19]] = c[20];

    // FIXME: this code is duplicated in timetrol and appears to be identical.
    switch (new_c->magic_effect) {
      case MAGIC_EFFECT_SPEED:
        new_c->speed = new_c->original_stat;
        break;
      case MAGIC_EFFECT_ARMOUR:
        new_c->armour = new_c->original_stat;
        break;
      case MAGIC_EFFECT_VORPAL_BLADE:
        new_c->vorpal = new_c->original_stat;
        break;
      case MAGIC_EFFECT_IMMUNITY:
        new_c->magic_immunity = new_c->original_stat;
        break;
      case MAGIC_EFFECT_STRENGTH:
        new_c->physical_strength = new_c->original_stat;
        break;
      default:
        debug_printf("!!!!!!! weird logic in losespel() %d\n", new_c->magic_effect);
        Cconin();
    }    
    // switch (new_c->unknown15[4]) {
    //   case ...
    // }

    c[21] = 0;
    new_c->magic_effect_time_remaining = 0;
  }
}

void flash()
{
  int i, j;
  int16_t funk[3];
  Vsync();
  vbl_animation_off();
  for (i = 0; i < 30; i++) {
    for (j = 2; j < 15; j++) {
      funk[0] = rnd(1000);
      funk[1] = rnd(1000);
      funk[2] = rnd(1000);
      vs_color(handle, j, funk);
    }
    Vsync();
  }
  Setpalette(newpal);
  Vsync();
  vbl_animation_on();
}

int cast_out(int pc)
{
  uint8_t *c = curmon[pc];
  curmon_t *new_c = &new_curmon[pc];
  player_t *pt;
  uint8_t *p;
  zline_t *z;
  char *wt;
  uint8_t *t = NULL;
  room_object_t *object = NULL;
  curmon2_t *new_t = NULL;
  int k, m, flag = 0, dam, j, trap, num, target, i, x, y;
  char *w = get_name(pc);

  debug_printf("> cast (out)\n");
  
  // Who is casting?
  // Monsters only:
  if (pc > 3) {
    new_c = &monsters[pc - 4];

    //if (c[58] != 16) {
    if (new_c->monster_type != MONSTER_MELKTHROP) {
      // Melkthrop gets a name, everyone else gets "the X"
      sprintf(junk, "%s", "The ");
      sprintf(&junk[4], "%s", w);
      w = junk;

      // FIXME we probably don't need to use a global buffer for this string
    }

    // num = c[10];
    num = new_c->spell_cast;
    //target = c[39];
    target = new_c->attack_target;
    
    t = curmon[target];
    new_t = &new_curmon2[target];

    if (!los(pc, t[24], t[25])) {
      flag = 1; 
    }

    wt = get_name(target);
  }

  // Players only:
  if (pc < 4) {
    pt = &players[pc];

    flag = 0;

    // This is the spell number that was cast (index into array plus one)
    //num = c[10];
    num = pt->spell_cast;

    if (spelinfo[num - 1][0] != 2) {
      target = c[7]; // ...While this version is for player characters
      debug_printf("! The target is character %d\n", target);

      t = curmon[target];
      new_t = &new_curmon2[target];
      debug_printf("! spell target: new_t is new_curmon + %d\n", new_t - new_curmon2);

      if (!t[0] || t[30] != crum || !los(pc, t[24], t[25]))  {
        flag = 1;
      }
      wt = get_name(target);
    } else {
      target = c[9]; // ...And this version is for objects!
      debug_printf("! The target is object %d\n", target);

      // t = crumobj[target];
      object = &crumobj[target];

      // wt = obj[t[0]];
      wt = obj[object->object_id];
      
      // if (t[0] == 0) {
      if (object->object_id == 0) {
        flag = 1;
      }
    }
  }
    
  if (spelinfo[num - 1][0] == 0) {
    flag = 0;
  }

  if (flag) {
    prnt("-> %s's %s Spell has no target!", w, spell[num - 1]);
    return 1;
  }

  if (num != 13) {
    prnt("-> %s casts the %s Spell!", w, spell[num - 1]);
  }
  flash();

  int randomness;

  switch (num) {
    case 1:
      /* cure light wounds but not poison */
      // t is a curmon object
      randomness = rnd(20);
      t[1] -= 5 + curmon[pc][51] + randomness;
      new_t->monster.damage -= 5 + new_curmon2[pc].monster.magic_level + randomness;

      if ((int8_t)t[1] < 0) {
        t[1] = 0;
        new_t->monster.damage = 0;
      }

      break;

    case 2: /* heavy duty search */
      num = c[37];

      // Searching chance out of 100, i.e. guaranteed result:
      c[37] = 120;
      new_c->perception = 120;
      
      // Search action
      search_out(pc);

      c[37] = num; // put back to original value
      new_c->perception = num;

      break;

    case 3:  /* the infamous freeze spell */
      // t is a curmon object    
      if (savthrow(target, c[51])) {
        break;
      }

      if (t[16] == 0) {
        prnt("-> The spell fails!");
        break;
      }

      losespel(target);
      t[16] = 50 + 5 * c[51];
      t[19] = 0;
      t[20] = 1;
      t[21] = t[16] / 5;

      // Crash here:
      // printf("--> t is %p, new_t is %p\n", t, new_t);
      new_t->monster.time_until_next_move = 50 + (5 * new_c->magic_level);
      new_t->monster.magic_effect = MAGIC_EFFECT_NONE;
      new_t->monster.original_stat = 1;
      new_t->monster.magic_effect_time_remaining = new_t->monster.time_until_next_move / 5; // Note we just set this value earlier

      break;

    case 4:  /* the unvenom spell */
      // t is a curmon
      t[47] = 0;
      new_t->monster.poisoned = 0;
      break;

    case 5:  /* vorpal blade */
      // t is a curmon (player)
      // if (target > 3) {
      if (IS_MONSTER(target)) {
        break;
      }

      losespel(target);

      t[20] = t[43];
      t[43] = 1;
      t[19] = 43;
      t[21] = 20 + 2 * c[51];
      new_t->player.original_stat = new_t->player.vorpal;
      new_t->player.vorpal = 1;
      new_t->player.magic_effect = MAGIC_EFFECT_VORPAL_BLADE;
      new_t->player.magic_effect_time_remaining = 20 + (2 * new_c->magic_level);

      break;

    case 6:  /* speed spell */
      // t is a curmon
      losespel(target);

      t[20] = t[11];
      t[11] = 1;
      t[19] = 11;
      t[21] = 20 + 2 * c[51];
      new_t->monster.original_stat = new_t->monster.speed;
      new_t->monster.speed = 1;
      new_t->monster.magic_effect = MAGIC_EFFECT_SPEED;
      new_t->monster.magic_effect_time_remaining = 20 + (2 * new_c->magic_level);

      break;

    case 7:  /* armor spell */
      // t is a curmon
      losespel(target);

      t[20] = t[12];
      t[12] += c[51];
      t[19] = 12;
      t[21] = 20 + 2*(c[51]);
      new_t->monster.original_stat = new_t->monster.armour;
      new_t->monster.armour += new_c->magic_level;
      new_t->monster.magic_effect = MAGIC_EFFECT_ARMOUR;
      new_t->monster.magic_effect_time_remaining = 20 + (2 * new_c->magic_level);

      break;

    case 8: /* disarm trap */
      // t is a crumobj    
      // trap = t[2];
      trap = object->trap;
      
      if (trap > dismax || trap == 0) {
        return 1;
      }

      // t[2] = 0;
      object->trap = 0;

      untrap(target);
      break;

    case 9: /*  bolt */
    case 12: /* fireball */
    case 16: /* prism */
      // t is a curmon

      // Bolt
      if (num == 9) {
        dam = 10;
        j = 1;
      }
      // Fireball
      if (num == 12) {
        dam = 20;
        j = 0;
      }
      // Prism
      if (num == 16) {
        dam = 40;
        j = 2;
      }

      if (!los(pc, t[24], t[25])) {
        prnt("-> But the target is out of sight!");
        return 1;
      }

      Vsync();
      vbl_animation_off();
      fireball(c[24], c[25], t[24], t[25], j);
      explode(t[24], t[25], j);
      if (savthrow(target,c[51])) {
        break;
      }
      damage(target, dam + rnd(10));
      break;

    case 10: /* thief spell */
      // t is a crumobj - but we don't seem to need it
      // num = c[37];
      num = new_c->perception;

      // Pump up the perception skill
      c[37] = 120;
      new_c->perception = 120;

      // Rook/snoop probably
      rob_listen_out(pc);
      
      // Return it to the original value
      c[37] = num;
      new_c->perception = num;

      break;

    case 11:  /* fear spell */
      // t is a curmon    
      if (savthrow(target, c[51])) {
        break;
      }
      losespel(target);

      t[20] = t[36];
      t[36] = 1;
      t[19] = 36;
      t[21] = 40 + 2*(c[51]);
      new_t->monster.original_stat = new_t->monster.flee;
      new_t->monster.flee = 1;
      new_t->monster.magic_effect = MAGIC_EFFECT_FEAR;
      new_t->monster.magic_effect_time_remaining = 40 + (2 * new_c->magic_level);

      damage(target, 0);
      break;

    case 13:  /* blink spell */
      // t is a curmon    
      if (zline[c[26]][c[27]].monster != 0) {
        prnt("-> %s's blink spell fails!", w);
        break;
      }

      x = t[24];
      y = t[25];

      t[35] = 0;
      new_t->monster.stink_lines = 0;

      prnt("-> %s blinks out of reality for an instant!", wt);
      explode(x, y, 0);
      Vsync();
      storsc(storbuf[target], 16 * x, 16 * y, 1, addr);
      zline[x][y].monster = 0;

      t[24] = c[26];
      t[25] = c[27];
      new_t->monster.x = new_c->dest_x;
      new_t->monster.y = new_c->dest_y;

      zline[t[24]][t[25]].monster = target;
      
      if (target < 4 && t[41] > 0) {
        setlite(target, t[24] - x, t[25] - y); 
      }

      x = c[26];
      y = c[27];

      if (zline[t[24]][t[25]].unknown5 > 0 || new_rumdata[crum].is_lit) {
        explode(x, y, 0);
        drawsq(x, y);
      }

      t[15] = 8;
      new_t->monster.command = ACTION_WAIT;

      break;

    case 14: /* reveal */
      // no t for reveal   
      for (i = 1; i < 19; i++) {
        // c = crumobj[i];
        room_object_t *obj2 = &crumobj[i];

        // if (c[8] == 0) {
        if (obj2->visible == 0) {
          // c[8] = 1;
          obj2->visible = 1;
          // c is a crumobj! no need to do new_c

          // zline[c[6]][c[7]][1] = i;
          zline[obj2->x][obj2->y].visible_object = i;

          // if (new_rumdata[crum].is_lit || zline[c[6]][c[7]][5] > 0) {
          //   blt(&bitmap[c[0]],16*(c[6]),16*(c[7]));
          // }
          if (new_rumdata[crum].is_lit || zline[obj2->x][obj2->y].unknown5 > 0) {
            blt(&bitmap[obj2->object_id], 16 * obj2->x, 16 * obj2->y);
          }
        }       
      }
      break;

    case 15: /* heal, you sumbitch */
      // t is a curmon    
      t[1] = 0;
      t[47] = 0;
      new_t->monster.damage = 0;
      new_t->monster.poisoned = 0;

      break;

    case 17: /* block head */
      // t is a crumobj    
      // I think this actually blocks doorways and thus turns off your police pursuit flags.
      flag = 0;
      // Player and NPCs only
      for (i = 0; i < 4; i++) {
        if (curmon[i][0] && curmon[i][30] == pursuit[2]) {
           prnt("-> %s holds the %s spell to wait for friends!", w, spell[num - 1]);
           flag = 1;
           break;
        }
      }

      if (flag) {
        // FIXME
        // But how? If t is a crumobj there are only [9]. I suspect this was never tested and is 
        // probably a bug.
        t[16] = 6;
        return 0;
      }

      // if (pursuit[2] == t[3]) {
      if (pursuit[2] == object->target) {
        pursuit[0] = 0;
        pursuit[1] = 0;
        pursuit[2] = 0;
      }

      break;

    case 18: /* charm old scratch */
      // t is a curmon    
      if (savthrow(target,c[51])) {
        break;
      }
      losespel(target);
      t[38] = 1;
      t[20] = 0;
      t[19] = 38;
      t[21] = 20 + 2 * c[51];
      new_t->monster.controlled = 1;
      new_t->monster.original_stat = 0;
      new_t->monster.magic_effect = MAGIC_EFFECT_CHARM;
      new_t->monster.magic_effect_time_remaining = 20 + (2 * new_c->magic_level);

      check_curmon("charm");
      dorep();
      break;

    case 19: /* firewall */
      if (specbuf.wallfire_turns != 0) {
        prnt("-> The existing wall of fire prevents a second spell!");
        break;
      }

      specbuf.wallfire_turns = c[51] / 3;
      specbuf.wallfire_xy = c[5] + 16 * c[6];
      for (i = -1; i < 2; i++) {
        for (j = -1; j < 2; j++) {
          z = &zline[c[5] + i][c[6] +j];
          // if (z->unknown0 == 1) {
          if (z->type == MAP_SQUARE_TYPE_1) {
            z->unknown6 = 1;
            z->unknown5 += 1;
            drawsq(c[5] + i, c[6] + j);
          }
        }
      }
      break;

    case 20:  /* destroy an object */
      // t is a crumobj
      // if (t[2] > dismax || t[3] > 0 || t[0] == 1) {
      if (object->trap > dismax || object->target > 0 || object->object_id == OBJECT_DOOR) {
        // I guess you can't destroy doors
        prnt("-> The spell inexplicably fails!");
        break;
      }

      // explode(t[6],t[7],0);
      explode(object->x, object->y, 0);
      destroy(1, target);
      break;

    case 21: /* summon some kinda monsters */
      // no target for summon
      j = 1 + rnd(7); // Monster type to summon.
      i = 1 + rnd(6); // Number to summon
      
      if (pc < 4) {
        // XY for players. This might be where you clicked?
        x = c[5];
        y = c[6];
      } else {
        // XY for monsters - around the monster themselves
        x = t[24];
        y = t[25];
      }

      // Activate monsters
      activate_monsters(j, i, x, y);
      
      // Loop over the non-player monsters
      for (i = 4; i < 12; i++) {
        // If the monster type we're summoning matches the type in curmon[i]...
        if (curmon[i][58] == j) { // 58 = monster type.
          // Then we set something unknown here
          curmon[i][38] = 1;
          new_curmon[i].controlled = 1;
        }
      }

      dorep();
      break;

    case 22: /* death */
      // t will be a curmon here
      if (savthrow(target, c[51])) {
        break;  
      }

      t[0] = 0;
      new_t->monster.in_use = 0;

      damage(target, 1 + t[2] + t[12]);
      break;

    case 23: /* bringin back the dead */
      // t is a crumobj here (a corpse)
      if (t[0] < 38 || t[0] > 40) {
        prnt("-> The life spell does not work on %ss!", wt);
        break;
      }

      k = 41 - t[0];
      
      for (i = 0; i < 14; i++) {
        invnpc[k][i] = 0;
      }

      if (target > 13) {
        xobj(t[0], crum);
      }

      p = putbuf;
      m = 0;
      while (m < 320) {
        if (*(p+m+3) != crum || *(p+m+2) != target) {
          m += 4;
          continue;
        }
        putaway(k, *(p+m+1));
        p[m] = *(p+m+1) = *(p+m+2) = *(p+m+3) = 0;
      }

      x = t[6];
      y = t[7];

      destroy(1, target);
      explode(x, y, 0);
      activate_monsters(-k, 1, x, y);         
      prnt("-> Eirik shakes his head and mutters `Crom, my eyes spin! But I still live! "
        "I do not wish to know the ensorcelment used to do this.'");
      break;

    case 24:  /* time to teleport */
      // no target t for teleport

      if ((k = c[52]) == 0) {
        prnt("-> The teleport invocator cannot find the inline mana thread!");
        break;
      }

      crum = -1;
      x = (c[53])%16;
      y = (c[53])/16;

      // Players only
      for (j = 0; j < 4; j++) {
        c = curmon[j];
        new_c = &new_curmon[j];

        if (c[0] == 1) {
          c[24] = x + j/2 - (j%2);
          c[25] = y - (j+1)/2 + ((j+1)%2);
          c[30] = k;

          new_c->x = x + (j / 2) - (j % 2);
          new_c->y = y - ((j + 1) / 2) + ((j + 1) % 2);
          new_c->current_room = k;
        }
      }
  }

  debug_printf("< o2\n");
  return 1;
}


int savthrow(int npc, int mag)
{
  uint8_t *c = curmon[npc];
  char *w = get_name(npc);

  if (rnd(100) < (c[51] - mag) * 8 || c[54] > 0) {

    // Check to see if the prefix "the" will be applied
    // if (npc < 4 || curmon[npc][3] == 10) {
    // if (IS_CHARACTER(npc) || new_curmon2[npc].monster.name_id == MONSTER_NAME_MELKTHROP) {
    if (NEEDS_DEFINITE_ARTICLE(npc)) {
      prnt("-> The %s resists the spell!", w);
    } else {
      prnt("-> %s resists the spell!", w);
    }

    return ERR_SUCCESS;
  }

  return ERR_FAILURE;
}
