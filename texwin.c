#include "tos_compat.h"

#include "globals.h"
#include "blt.h"

// Putting the scroll where the text appears on the screen
void texwin()
{
  int i;

  // Placing bitmap 131 every 16 pixels downward from (240, 128) to (240, 192)
  // and bitmap 199 on the left edge of screen, same vertical positions.
  // Maybe the sides of the scroll.
  //for (i = 16; i < 25; i += 2) {
  for (i = 16; i < 23; i += 2) {
    // row 15, i.e. pixel 240
    blt(&bitmap[131], 16 * 15, 8 * i); // Right edge paper scroll
    blt(&bitmap[199], 0, 8 * i); // Left edge paper scroll
  }

  // Now the 4 corners. bitmap 129 on the left, 130 on the right.
  blt(&bitmap[129], 0, 128);
  blt(&bitmap[129], 0, 186);

  blt(&bitmap[130], (16 * 15) - 2, 128);
  blt(&bitmap[130], (16 * 15) - 2, 186);

  // Draw a big white square where the paper part of the scroll is:
  int16_t paper[4] = {8, 128, 247, 199};
  vsf_interior(handle, 1);
  vsf_style(handle, 0);
  vsf_color(handle, 1);  
  v_bar(handle, paper);
}

