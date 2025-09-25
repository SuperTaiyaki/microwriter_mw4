#include "cdp1802.h"
#include "display.h"

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <termios.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>

#include <curses.h>
#include <SDL2/SDL.h>

// would be nice: Status line showing the 6 keys and what will be sent next round

void outp(int port, uint8_t data)
{
   if (port == 0x02)
   {
      instruction_register(data);
   }
   else if (port == 0x03)
   {
      character_register(data);
   }
}

int serial = -1;
int open_port(void)
{
/*   int fd = open("/dev/ttyACM0", O_RDWR | O_NOCTTY | O_NDELAY);

   if (fd == -1)
   {
      perror("open_port: Unable to open /dev/ttyf1 - ");
   }
   else
   {
      fcntl(fd, F_SETFL, 0);
   }

   */
   return 99; // was meant to be stdin but whatever
}

// make a PR:
// extern the thing in the header
// update the documentation URLs to wayback machine
// add help to the getopt
// is there a simple library I can use to monitor keyboard state without going to SDL?


uint8_t scan = ~0x00;

// ARRRGH need to do something different and try to maintain the key matrix using getch()
// call this every loop to get the scan, maybe?

// global so it can be pulled by the display
uint8_t current_scan = ~0x00;
void update_input()
{
   //int cc = getch();
   SDL_Event event;
   while (SDL_PollEvent(&event)) {
       SDL_KeyboardEvent *key = (SDL_KeyboardEvent *)&event;
       int mask = 0;
       if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
           if (key->keysym.sym == SDLK_a) {
               mask = 0x40;
           } else if (key -> keysym.sym == SDLK_o) {
               mask = 0x20;
           } else if (key -> keysym.sym == SDLK_e) {
               mask = 0x10;
           } else if (key -> keysym.sym == SDLK_u) {
               mask =0x08;
           } else if (key -> keysym.sym == SDLK_i) {
               mask = 0x02;
           } else if (key -> keysym.sym == SDLK_d) {
               mask = 0x01;
           }

           if (mask != 0) {
               if (event.type == SDL_KEYDOWN) {
                   scan &= ~mask;
               } else {
                   scan |= mask;
               }
           }
       }

   }
   /*
   if (cc != ERR) {
       // uint8_t scan = ~0x00;
       if (cc == 'a') {
           current_scan &= ~0x40;
       }
       if (cc == 'o') {
           current_scan &= ~0x20;
       }
       if (cc == 'e') {
           current_scan &= ~0x10;
       }
       if (cc == 'u') {
           current_scan &= ~0x08;
       }
       if (cc == 'i') {
           current_scan &= ~0x02;
       }
       if (cc == 'd') {
           current_scan &= ~0x01; // command
       }
       if (cc == ' ') {
           scan = current_scan;
           current_scan = ~0x00;
       }
   }
   */
}


uint8_t serial_port_keys(int fd)
{
   static uint8_t last_keys = 0xff;

   //fprintf(stderr, "Update  input with %c\n", scan);
   return scan;

   // maybe this is unneeded now...
   //write(fd, "\r", 1);

   /*
   int cc = getch();
   if (cc != ERR) {
       if (cc == 'a') {
           scan &= ~0x20; // -> line break? (tick thing)
       }
       if (cc == 'o') {
           scan &= ~0x10; // -> o
       }
       if (cc == 'e') {
           scan &= ~0x08; // -> e
       }
       if (cc == 'u') {
           scan &= ~0x04; // no response
       }
       if (cc == 'i') {
           scan &= ~0x02;
       }
       if (cc == 'h') {
           scan &= ~0x01;
       }
       // hey where does release happen?
       // oh fuck. It doesn't! HRMMMM that's a pain.
       // back to my SDL input stuff?
       // I don't see another good way, bah.
       // ok, this is kind of shit but
       // hold the key state here, and on space execute it
       if (cc == ' ') {
           last_keys = scan;
           scan = ~0x0;
           return last_keys;
       }
       return last_keys;

   } else {
       return last_keys;
   }
   */

   /*if (read(fd, ac, sizeof(ac)) != sizeof ac)
   {
      return last_keys;
   }
   else if (strlen(ac) >= 6)
   {
      uint8_t scan = ~0x00;

      ac[6] = 0;

      scan &= ac[5] == '0' ? ~0x01 : 0xff;
      scan &= ac[4] == '0' ? ~0x02 : 0xff;
      scan &= ac[3] == '0' ? ~0x08 : 0xff;
      scan &= ac[2] == '0' ? ~0x10 : 0xff;
      scan &= ac[1] == '0' ? ~0x20 : 0xff;
      scan &= ac[0] == '0' ? ~0x40 : 0xff;

      last_keys = scan;
      printf("Read key %x\n", scan);
      return scan;
   }
   else
   {
      return last_keys;
   }
   */
}

int stop;

void handler(int signal)
{
   if (signal == SIGINT)
   {
      stop = 1;
   }
}

uint8_t keys[0x100];
uint32_t key_total;
uint32_t key_index;
uint32_t dwell;

uint8_t key_to_code(uint8_t key)
{
   uint8_t scan = 0xff;

   scan &= key & 1 << 5 ? ~0x01 : 0xff;   // probably the command button
   scan &= key & 1 << 4 ? ~0x02 : 0xff;   // space
   scan &= key & 1 << 3 ? ~0x08 : 0xff;   // e
   scan &= key & 1 << 2 ? ~0x10 : 0xff;   // o
   scan &= key & 1 << 1 ? ~0x20 : 0xff;   // s
   scan &= key & 1 << 0 ? ~0x40 : 0xff;   // u

   return scan;
}


int inp(int addr)
{
   uint8_t data = 0;

   if (addr == 0x04) /* Keyboard port. */
   {
      /*if (key_index < key_total)
      {
         data = key_to_code(keys[key_index]);

         printf("@0x%02x\n", keys[key_index]);

         if (dwell < 2)
         {
            ++dwell;
         }
         else
         {
            dwell = 0;
            ++key_index;
         }
      }
      // wait 0 should work...
      // the read needs to hit a full 6+ chars, I guess?
      else if (serial >= 0)
      {*/
         data = serial_port_keys(serial);
         /*
      }
      else
      {
         stop = 1;
      }
      */
   }

   return data;
}

void interrupt()
{
   if (IE == 0)
   {
      return;
   }
   IE = 1;
   T = P | (X << 4);
   X = 2;
   P = 1;
}

int main(int argc, char *argv[])
{
   int opt = -1;
   int rom = -1;
   int in = -1;
   int out = -1;

   while ((opt = getopt(argc, argv, "sr:i:o:dc")) != -1)
   {
      switch (opt)
      {
         case 's':
            serial = open_port();
            fprintf(stderr, "serial enabled\n");
            break;
         case 'r':
            rom = open(optarg, O_RDONLY);
            if (rom < 0)
            {
               assert(0);
            }
            break;
         case 'i':
            in = open(optarg, O_RDONLY);
            if (in < 0)
            {
               assert(0);
            }
            break;
         case 'o':
            unlink(optarg);
            out = open(optarg, O_WRONLY | O_CREAT, 0666);
            break;
         case 'd': /* Reset to defaults, otherwise only a few keys may be entered. */
            keys[key_total++] = 0x00;
            keys[key_total++] = 0x2f;
            keys[key_total++] = 0x00;
            keys[key_total++] = 0x26;
            keys[key_total++] = 0x00;
            keys[key_total++] = 0x26;
            keys[key_total++] = 0x00;
            keys[key_total++] = 0x2b;
            keys[key_total++] = 0x00;
            keys[key_total++] = 0x10;
            keys[key_total++] = 0x00;
            break;
         case 'c':
            clear_flag = 1;
            break;
         default:
            exit(EXIT_FAILURE);
      }
   }

   argv += optind;
   argc -= optind;

   while (argc > 0)
   {
      printf("%s\n", *argv);
      keys[key_total++] = 0;
      keys[key_total++] = strtoul(*argv, 0, 0);
      ++argv;
      --argc;
   }

   keys[key_total++] = 0;

   if (signal(SIGINT, handler) == SIG_ERR)
   {
      perror("signal sigint install handler fail");
   }

   if (in >= 0)
   {
      read(in, M, sizeof M);
   }
   else if (rom >= 0)
   {
      read(rom, M, sizeof M);
   }
   else
   {
      printf("no image to run\n");
      exit(EXIT_FAILURE);
   }

   // if serial etc.
   // ARRRGH if I'm going to use curses the entire renderer needs to be rewritten
   /*
   initscr();
   cbreak();
   noecho();
   nodelay(stdscr, true);
   */
   display_init();
   printf("DIsplay init done\n");


   /* These appear to be necessary. */
   EF1 = 1;
   M[0xffff] = 0xff;

   struct timespec *delay = calloc(1, sizeof(struct timespec));
   //                _   _
   delay->tv_nsec = 1000; // Real clock is 3-5MHz (the chip, anyway) - 10MHz is reasonable

   while (!stop)
   {
      nanosleep(delay, 0); // where the hell is null??
      update_input();
      int idle = !step();

      if (idle)
      {
         interrupt();
      }
   }

   if (out > 0)
   {
      write(out, M, sizeof M);
      close(out);
   }
   SDL_Quit();
}
