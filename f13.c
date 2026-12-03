#include "globals.h"
#include "startaux.h"
#include "start.h"
#include "caux.h"
#include "torches.h"
#include "trapaux.h"
#include "dist.h"

#include "f5.h"

int give_in(int pc)
{
  uint8_t *c = curmon[pc];
  curmon2_t *new_c = &new_curmon2[pc];
  char *w = (pc == 0 ? pname : name[c[3]]);
  int ret, tar;
  int16_t x, y;

  if (outside) {
    return 0;
  }

  if (c[45] == 0) {
    error(27);
    return 0;
  }

  domsg(3);
  header(w);
  winker = pc + 1;
  sgetxy(&x, &y, 0, 0, 0, &ret);
  undomsg();
  winker = 0;
  tar = zline[x][y].monster;

  if (!los(pc,x,y)) {
    error(ERROR_NO_LINE_OF_SIGHT);
    return 0;
  }

  if ((tar == 0 && (curmon[0][24] != x || curmon[0][25] != y)) || tar > 3) {
    error(ERROR_NO_CHARACTER);
    return 0;
  }

  c[7] = tar;
  c[8] = c[9] = 0;
  c[15] = 13;
  c[16] = c[11];

  new_c->player.target = tar;
  new_c->player.target_inventory = 0;
  new_c->player.target_object = 0;
  new_c->player.command = ACTION_GIVE;
  new_c->player.time_until_next_move = new_c->player.speed;

  return 1;
}

int give_out(int pc)
{
  uint8_t *c = curmon[pc];
  curmon2_t *new_c = &new_curmon2[pc];
  room_object_t *z;
  uint8_t *t;
  char *wt, *w = (pc == 0 ? pname : name[c[3]]);
  int tar = c[7], x, y, d, miss, i, j, k;
  t = curmon[tar];
  curmon2_t *new_t = &new_curmon2[tar];

  x = t[24];
  y = t[25];
  d = dist(c[24], c[25], x, y);
  wt = (tar == 0 ? pname : name[t[3]]);

  if (!los(pc, x, y)) {
    prnt("-> %s cannot see %s to give the %s!", w, wt, obj[c[45]]);
    return 1;
  }

  if (!adjac(pc, x, y)) { /* gotta throw the damned thing */
    miss = 0;
    if (rnd(100) > 5 * (c[50]) - 5 * d) {
      miss = 1;
    }
    
    i = j = k = 0;

    if (miss || zline[x][y].visible_object != 0) {
      do {
        k++;
        i = 2 - rnd(5);
        j = 2 - rnd(5);
      // } while (k < 20 && (zline[x + i][y + j].visible != 0 || zline[x + i][y + j].unknown0 != 1));
      } while (k < 20 && (zline[x + i][y + j].visible_object != 0 || zline[x + i][y + j].type != MAP_SQUARE_TYPE_1));
    }
    
    if (k == 20) {
      prnt("-> %s cannot spot a place to which to throw the %s!", w, obj[c[45]]);
      return 1;
    }

    prnt("-> %s throws the %s to %s!", w, obj[c[45]], wt);

    k = rumslot();
    // k could be 1 to 18 here
    z = &crumobj[k];
    
    if (k > 13) {
      // Now k should be 14 to 18
      storobj(c[45],x+i,y+j);
      // rumdata[crum][134+k] = c[45];
      // k - 14 could be 0 to 4. The array is actually 0 to 8
      new_rumdata[crum].room_unknown_3[k - 14] = c[45];
    }

    // z[0] = c[45];
    // z[1] = 1;
    // z[6] = x+i;
    // z[7] = y+j;
    // z[4] = c[45];
    // z[5] = -1;
    // z[8] = 1;
    // z[2] = z[3] = 0;
    z->object_id = new_c->monster.poison_mode_2;
    z->movable = 1;
    z->x = x+i;
    z->y = y+j;
    z->nmsg = new_c->monster.poison_mode_2;
    z->hide = -1;
    z->visible = 1;
    z->trap = 0;
    z->target = 0;

    c[45] = 0;
    new_c->monster.poison_mode_2 = 0;

    zline[x + i][y + j].visible_object = k;

    // if (rumdata[crum][30] || zline[x+i][y+j][5] > 0)
    if (new_rumdata[crum].is_lit || zline[x + i][y + j].unknown5 > 0) {
      drawsq(x + i, y + j);
    }

    return 1;
  }

  // prnt("-> %s gives the %s to %s.", w, obj[c[45]], wt);
  prnt("-> %s gives the %s to %s.", w, obj[new_c->monster.poison_mode_2], wt);

  if (t[45] != 0) {
    putaway(tar, t[45]);
  }

  c[8] = c[45];
  new_c->monster.target_inventory = new_c->monster.poison_mode_2;
  // t[45] = c[45];
  t[45] = new_c->monster.poison_mode_2;
  new_t->monster.poison_mode_2 = new_c->monster.poison_mode_2;
  
  if (t[45] == 45) {
    t[44] = c[44];
    new_t->monster.poison_mode_2 = new_c->monster.poison_mode_2;

    c[44] = 0;
    new_c->monster.bane = 0;
  }

  if (t[32] == 0 && t[45] < 46 && t[45] > 40) {
    t[32] = t[45];
    new_t->monster.poison_mode_1 = new_t->monster.poison_mode_2;
  }

  c[45] = 0;
  new_c->monster.poison_mode_2 = 0;

  return 1;
}
