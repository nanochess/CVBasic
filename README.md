# CVBasic compiler v0.9.3
*(c) Copyright 2024-2026 Óscar Toledo Gutiérrez*
*https://nanochess.org/*

CVBasic is a BASIC language cross-compiler with a syntax alike to QBasic. It supports the following platforms:

* Colecovision (supporting bank switching with Megacart mapper)
* Sega SG-1000 / SC-3000  (supporting bank switching with Sega mapper)
* MSX 1 and MSX 2 (supporting bank switching with ASCII16 mapper)
* Texas Instruments TI-99/4A (courtesy of @tursilion, supporting bank switching)
* Spectravideo SVI-318 / 328.
* Sord M5.
* Memotech MTX.
* Vtech Creativision (Dick Smith's Wizzard / Laser 2001).
* Tatung Einstein.
* Casio PV2000.
* Hanimex/Soundic Pencil II.
* NABU PC.
* Sega Master System (supporting bank switching with Sega mapper)
* Sega Game Gear (supporting bank switching with Sega mapper)
* NES/Famicom (supporting bank switching using mapper 30 - UNROM 512)

The CVBasic compiler can create programs up to 1 MB using the BANK statements (using 16K bank switching on most platforms, 8k on TI-99/4A). 

One of the advantages of using CVBasic is that all the programs can be compiled for all the platforms with mostly no modifications at all. Although the compiler started supporting only Z80, now this includes the 6502 based Creativision, and TMS9900 based TI-99/4A. This way it achieves a truly portable BASIC across the common theme: the video processor Texas Instruments TMS9128/9129.

Porting to MSX2 is relatively easy. You only need to use MODE 4 for enabling the extended video mode, and create 16-byte color tables for sprites, and use these with DEFINE SPRITE COLOR.

Currently, Sega Master System, Sega Game Gear and NES/Famicom are the most different in video terms, although the compiler shares the core, the sprites are 8x16 and each pixel can have a different color, so the games aren't directly portable, but very easily translated. The examples include SMS and NES/Famicom versions for every game so you can see the required changes.

The following files compose the compiler:

    cvbasic.h                   The CVBasic compiler global definitions.
    cvbasic.c                   The CVBasic compiler C language source code.
    cpu6502.h                   6502 code headers.
    cpu6502.c                   6502 code generation.
    cpu9900.h                   TMS9900 code headers.
    cpu9900.c                   TMS9900 code generation.
    cpuz80.h                    Z80 code headers.
    cpuz80.c                    Z80 code generation.
    driver.h                    Driver headers.
    driver.c                    Driver for all processors.
    node.h                      Tree node headers.
    node.c                      Tree node creation and optimization.
    LICENSE.txt                 Source code license

    cvbasic_prologue.asm        Prologue file needed for compiled programs.
    cvbasic_epilogue.asm        Epilogue file needed for compiled programs.
    cvbasic_6502_prologue.asm   Prologue file needed for Creativision compiled programs.
    cvbasic_6502_epilogue.asm   Epilogue file needed for Creativision compiled programs.
    cvbasic_9900_prologue.asm   Prologue file needed for TMS9900 compiled programs.
    cvbasic_9900_epilogue.asm   Epilogue file needed for TMS9900 compiled programs.
    cvbasic_nes_prologue.asm    Prologue file needed for NES/Famicom compiled programs.
    cvbasic_nes_epilogue.asm    Epilogue file needed for NES/Famicom compiled programs.

    manual.txt                  English manual for CVBasic

    README.md                   This file
    
    examples/bank.bas           Bank-switching example.
    examples/bank_nes.bas       Bank-switching example (NES/Famicom)
    examples/bank_sms.bas       Bank-switching example (Sega Master System)
    examples/brinquitos.bas     Jumping game.
    examples/brinquitos_nes.bas Jumping game (NES/Famicom)
    examples/brinquitos_sms.bas Jumping game (Sega Master System)
    examples/controller.bas     Controller test.
    examples/controller_nes.bas Controller test (NES)
    examples/cats_sms.bas       Cats example (Sega Master System)
    examples/demo.bas           Demo of graphics.
    examples/demo_nes.bas       Demo of graphics (NES/Famicom)
    examples/demo_sms.bas       Demo of graphics (Sega Master System)
    examples/face_joystick.bas  Moving face with joystick.
    examples/face_joystick_nes.bas  Moving face with joystick (NES/Famicom)
    examples/face_joystick_sms.bas  Moving face with joystick (Sega Master System)
    examples/happy_face.bas     Bouncing face.
    examples/happy_face_nes.bas Bouncing face (NES/Famicom).
    examples/happy_face_sms.bas Bouncing face (Sega Master System).
    examples/hello_world.bas    Hello World example.
    examples/music.bas          Music example.
    examples/oscar_compressed.bas  High-resolution graphics example compressed with Pletter.
    examples/oscar_compressed_sms.bas  High-resolution graphics example compressed with Pletter (Sega Master System)
    examples/oscar.bas          High-resolution graphics example.
    examples/oscar_nes.bas      High-resolution graphics example (NES/Famicom)
    examples/oscar_sms.bas      High-resolution graphics example (Sega Master System)
    examples/palette_msx2.bas   Example of palette support in MSX2
    examples/portrait.bas       Data used by demo.bas
    examples/portrait_sms.bas   Data used by demo_sms.bas
    examples/space_attack.bas   Game example.
    examples/space_attack_nes.bas   Game example (NES/Famicom)
    examples/space_attack_sms.bas   Game example (Sega Master System)
    examples/spinner.bas        Spinner / Roller Controller example (Colecovision)
    examples/test1.bas          Moving stars.
    examples/test2.bas          Arithmetic test.
    examples/test3.bas          Shows usage of SELECT CASE / END CASE
    examples/test3_sms.bas      Shows usage of SELECT CASE / END CASE (Sega Master System)
    examples/test4.bas          Benchmark and test of multiplication/division
    examples/test5.bas          Example of using the preprocessor
    examples/varptr.bas         VARPTR example for redefining graphics.
    examples/varptr_sms.bas     VARPTR example for redefining graphics (Sega Master System)
    examples/vgm.bas            VGM audio player for SN76489.
    examples/vgm_ay.bas         VGM audio player for AY-3-8910.
    examples/vgm_nes.bas        VGM audio player for NES/Famicom.
    examples/viboritas.bas      Game example.
    examples/viboritas_gg.bas   Game example (Sega Game Gear)
    examples/viboritas_msx2.bas Game example (MSX2)
    examples/viboritas_nes.bas  Game example (NES/Famicom)
    examples/viboritas_sms.bas  Game example (Sega Master System)
    examples/vramcopy.bas       VRAM copy example.
    examples/vramcopy_sms.bas   VRAM copy example (Sega Master System)


### Usage guide

Using CVBasic to compile a Colecovision program:

    cvbasic game.bas game.asm
    gasm80 game.asm -o game.rom -l game.lst

You need to assemble the output file using Gasm80 available from [http://github.com/nanochess/gasm80](http://github.com/nanochess/gasm80) (this assembler serves for all the platforms, including Creativision based on 6502 CPU)

Using CVBasic to compile a Sega SG1000/SC3000 program:

    cvbasic --sg1000 game.bas game.asm
    gasm80 game.asm -o game.rom

Using CVBasic to compile an MSX program for 8K RAM (wider compatibility) and 16K RAM:

    cvbasic --msx game.bas game.asm
    gasm80 game.asm -o game.rom

    cvbasic --msx -ram16 game.bas game.asm
    gasm80 game.asm -o game.rom

    cvbasic --msx -ram16 -konami game.bas game.asm
    gasm80 game.asm -o game.rom
    
For bank-switched programs the default mapper is ASCII16, but you have the option of using a standard Konami 8K mapper using the -konami switch.

Using CVBasic to compile an MSX2 program for 8K RAM (wider compatibility) and 16K RAM:

    cvbasic --msx2 game.bas game.asm
    gasm80 game.asm -o game.rom

    cvbasic --msx2 -ram16 game.bas game.asm
    gasm80 game.asm -o game.rom

    cvbasic --msx2 -ram16 -konami game.bas game.asm
    gasm80 game.asm -o game.rom
    
For bank-switched programs the default mapper is ASCII16, but you have the option of using a standard Konami 8K mapper using the -konami switch.

Using CVBasic to compile a Colecovision Super Game Module program:

    cvbasic --sgm game.bas game.asm
    gasm80 game.asm -o game.rom

Using CVBasic to compile a Spectravideo SVI-318/328 program:

    cvbasic --svi game.bas game.asm
    gasm80 game.asm -o game.rom

Using CVBasic to compile a Sord M5 program (16K ROM):

    cvbasic --sord game.bas game.asm
    gasm80 game.asm -o game.rom

Using CVBasic to compile a Memotech MTX program:

    cvbasic --memotech game.bas game.asm
    gasm80 game.asm -o game.run
    
    cvbasic --memotech -cpm game.bas game.asm
    gasm80 game.asm -o game.com

Using CVBasic to compile a VTech Creativision (Dick Smith's Wizzard / Vtech Laser 2001) program:

    cvbasic --creativision game.bas game.asm
    gasm80 game.asm -o game.rom
    
You can use the -rom16 option to generate a 16K ROM instead of a 32K ROM, and it is provided utility/switch.c to switch the two 8K banks in a 16K ROM and run it with MAME, as MAME doesn't yet support 32K ROM. For 32K ROM you can use the [Creativision emulator](https://sourceforge.net/projects/creativisionemulator/), and the command line is:

    creativision -g -b ..\BIOS\BIOSCV.ROM -r game.rom

Using CVBasic to compile a Hanimex/Soundic Pencil II program (almost exactly like a Colecovision, but with 2K of RAM and different cartridge header):

    cvbasic --pencil game.bas game.asm
    gasm80 game.asm -o game.rom
    
Using CVBasic to compile a Tatung Einstein program:
    
    cvbasic --einstein game.bas game.asm
    gasm80 game.asm -o game.com
    
Using CVBasic to compile a Casio PV-2000 program (16k ROM):
    
    cvbasic --pv2000 game.bas game.asm
    gasm80 game.asm -o game.rom
    
Using CVBasic to compile a Texas Instruments TI-99/4A program:

    cvbasic --ti994a game.bas game.a99
    xas99.py -b -R game.a99
    linkticart.py game.bin game_8.bin "CARTNAME"
    
You require Python3 and the utilities from the xdt99 tool suite: [https://github.com/endlos99/xdt99](https://github.com/endlos99/xdt99)
    
The target is a stock TI-99/4A system with 32k memory expansion and joysticks. The cartridge binary can be used directly with the online emulator [js99er.net](js99er.net) or Classic99, and can be packed into an RPK for MAME (see README - TI99.md).

Using CVBasic to compile a NABU PC program:

    cvbasic --nabu game.bas game.asm
    gasm80 game.asm -o 000001.nabu
    zip game.npz 000001.nabu

    cvbasic --nabu -cpm game.bas game.asm
    gasm80 game.asm -o game.com

The .npz file is directly usable by [MAME NABU port v1.0.2](https://github.com/ontheslab/nabu-mame-builds/releases) (put it in the nabu directory). The 000001.nabu name is important or it doesn't work. I've used the script _boot-built-in-adapter-local.sh_

I don't have tested the COM files for NABU CP/M yet.

Using CVBasic to compile a Sega Master System program:

    cvbasic --sms game.bas game.asm
    gasm80 game.asm -o game.sms -sms
    
The -sms option of gasm80 will generate automatically a valid checksum so the game can run on a real console.

Using CVBasic to compile a Sega Game Gear program:

    cvbasic --gamegear game.bas game.asm
    gasm80 game.asm -o game.gg -sms
    
The -sms option of gasm80 will generate automatically a valid checksum so the game can run on a real console.

Using CVBasic to compile a NES/Famicom program:

    cvbasic --nes game.bas game.asm
    gasm80 game.asm -o game.nes
    

### Notes

The current official version is v0.9.2.

All platforms have been tested in emulation.

* Colecovision, MSX, and NES have been tested in real hardware by myself.
* Sega SG1000/SC3000 tested in real hardware by aotta.
* Spectravideo SVI-318/328 tested in real hardware by Tony Cruise.
* Creativision / Dick Smith's Wizzard tested in real hardware by Scouter3d.
* NABU tested in real hardware by Sektor and rietveld.
* Sega Master System tested in real hardware and Sega Genesis/Megadrive by myself.
* TI-99/4A tested in real hardware by retroclouds.

Untested:

* DEFINE VRAM READ is only tested for Colecovision/MSX, please test in your real hardware to check that the timing is right.

MSX/MSX2 controller support only handles the two joysticks and keyboard arrows (plus Space and M for buttons). The keys 0-9, Backspace and Return emulate the Colecovision keypad (CONT1.KEY only).

The Sega SG1000 and Sega Master System doesn't have any keypad, so CONT1.KEY and CONT2.KEY aren't operative, but the support includes compatibility with Sega SC3000 computer, and the keyboard can be used as first controller (code contributed by SiRioKD) and for CONT1.KEY using the keys 0-9, Delete and CR.

The Spectravideo SVI-328 only has one button in the joystick. The keyboard can be used for the second button (letter M) and to have keypad (CONT1.KEY only) using the keys 0-9, Backspace and Return.

The Sord M5 can only use binaries up to 16 kb, both joysticks are handled as controllers, and the keyboard emulate the Colecovision keypad (CONT1.KEY only) using the keys 0-9, Backslash/Del and Return.

The Tatung Einstein can only use binaries up to 32 kb, keyboard is handled as controller 1 (joystick not used), and it can also emulate the Colecovision keypad (CONT1.KEY only) using the keys 0-9, Del/Ins and Enter.

The Casio PV-2000 can only use binaries up to 16 kb, the keyboard and joystick are controller 1, and it can emulate the Colecovision keypad (CONT1.KEY only) using the keys 0-9, Home/Cls and Return.

The Creativision can only use binaries up to 32 kb, the joysticks are controller 1 and controller 2, and it can emulate the Coleocovision keypad (CONT1.KEY only) using the keys 0-9, Left and RETN.

The TI-99/4A can only generate non-banked binaries up to 24 kb. When banking, the fixed space is 24k and pages are 8k. Both joysticks are supported with a single button. The second button is simulated on the keyboard with control for player 1 and fctn for player 2. CONT1.KEY will also return uppercase ASCII characters from the keyboard in addition to the stock 0-9, #, * for compatibility with Coleco programs. No keypad is implemented for controller 2 - only the joystick. The program supports FCTN-= (Alt-= on PC emulation) to reset.

The NABU PC can only use binaries up to 32 kb, joysticks can be used for both controllers, keyboard arrows are handled as controller 1 (&lt;||| is the primary button and |||&gt; is the secondary button), and it can also emulate the Colecovision keypad (CONT1.KEY only) using the keys 0-9, Del and Enter.

The NES/Famicom translates Select to CONT.KEY = 10, and Start to CONT.KEY = 11.

Many people is developing games using CVBasic, feel free to check some of these examples at the [AtariAge Colecovision Programming forum](https://forums.atariage.com/forum/55-colecovision-programming/)


### People using CVBasic

There are some very good examples of games developed with CVBasic.

* Airlock II game by OriginalJohn. Demo available from [https://forums.atariage.com/topic/379104-cvbasic-airlock-ii-in-progress/](https://forums.atariage.com/topic/379104-cvbasic-airlock-ii-in-progress/)

* Akalabeth by nanochess. Video available at [https://www.youtube.com/watch?v=Shry64lalDU](https://www.youtube.com/watch?v=Shry64lalDU)

* astronave by Haranni. Demo available from [https://forums.atariage.com/topic/381647-astronave/](https://forums.atariage.com/topic/381647-astronave/)

* Barbarricade by Jess Ragan. Demo available from [https://forums.atariage.com/topic/390220-barbarricade-the-brick-breaking-game-where-the-bricks-break-you/](https://forums.atariage.com/topic/390220-barbarricade-the-brick-breaking-game-where-the-bricks-break-you/)

* Beachhead by Eric Damain. Demo screenshots [https://forums.atariage.com/topic/373822-beach-head-dev-log-cvbasic/](https://forums.atariage.com/topic/373822-beach-head-dev-log-cvbasic/)

* Boom by Atarius Maximus for NES/Famicom. Also in the _contrib_ directory. [https://forums.atariage.com/topic/384096-colecovision-fantalicious-basic-compiler-cvbasic-v090-now-with-nesfamicom-support/page/2/#findComment-5769427](https://forums.atariage.com/topic/384096-colecovision-fantalicious-basic-compiler-cvbasic-v090-now-with-nesfamicom-support/page/2/#findComment-5769427)

* Camelot Knights by nanochess. Available from [https://forums.atariage.com/topic/363252-camelot-knights-game/](https://forums.atariage.com/topic/363252-camelot-knights-game/)

* Chrono Runner for TI/99-4A by Fabrizio Luglio. Source code available from [https://github.com/fablug-wq/chrono-runner-ti99](https://github.com/fablug-wq/chrono-runner-ti99) and playable online at [https://ti994a.altervista.org/emul2026/ChronoRunner.php](https://ti994a.altervista.org/emul2026/ChronoRunner.php)
 
* Colecovania demo by Skywaffle. Video at [https://www.youtube.com/watch?v=ixlAEZ0GSis&ab_channel=MatthewKiehl](https://www.youtube.com/watch?v=ixlAEZ0GSis&ab_channel=MatthewKiehl)

* Crackpots by Eric Damain. Available from [https://forums.atariage.com/topic/388119-crackpots/](https://forums.atariage.com/topic/388119-crackpots/)

* Donkey.BAS by Claus Bækkel. Available for purchase from [https://forums.atariage.com/topic/366153-donkeybas-game-coded-in-cvbasic-0500/](https://forums.atariage.com/topic/366153-donkeybas-game-coded-in-cvbasic-0500/)

* Dragon's Descent by Revontuli. Demo available from [https://forums.atariage.com/topic/388152-dragons-descent-for-the-colecovision/](https://forums.atariage.com/topic/388152-dragons-descent-for-the-colecovision/)

* Duocide by Jess Ragan. Demo available from [https://forums.atariage.com/topic/379738-duocide-the-side-switching-shooter/](https://forums.atariage.com/topic/379738-duocide-the-side-switching-shooter/)

* Eye Brawls by Jess Ragan. Demo available from [https://forums.atariage.com/topic/387711-eye-brawls-the-rev-eye-val/](https://forums.atariage.com/topic/387711-eye-brawls-the-rev-eye-val/)

* Gorilla.BAS by nanochess. Available from [https://forums.atariage.com/topic/370716-gorillabas-for-colecovision/](https://forums.atariage.com/topic/370716-gorillabas-for-colecovision/)

* Gun Fight by Eric Damain. Video at [https://forums.atariage.com/topic/379102-gun-fight-dev-log-cvbasic/](https://forums.atariage.com/topic/379102-gun-fight-dev-log-cvbasic/)

* Hamurabi by Eric Damain. Available from [https://forums.atariage.com/topic/380392-hamurabi-dev-log-cvbasic/](https://forums.atariage.com/topic/380392-hamurabi-dev-log-cvbasic/)

* Jewels by DannyVdH. Available from [https://forums.atariage.com/topic/390921-jewels-game-build-in-adam-emulator-plugin-tools-cvbasic-new-graphics-editor/](https://forums.atariage.com/topic/390921-jewels-game-build-in-adam-emulator-plugin-tools-cvbasic-new-graphics-editor/)

* Jurl by Tonsomo Entertainment. Available from [https://tonsomo.itch.io/jurl-colecovision-edition](https://tonsomo.itch.io/jurl-colecovision-edition)

* Manhole by Eric Damain. Available from [https://electric-dreams.itch.io/manhole-for-colecovision](https://electric-dreams.itch.io/manhole-for-colecovision)

* Metro Wars by nanochess (MSX2). ROM available for download from [https://www.msxdev.org/2026/03/08/msxdev25-36-metro-wars/](https://www.msxdev.org/2026/03/08/msxdev25-36-metro-wars/)

* Monkey Moon by nanochess, example from the book **Programming Games for Colecovision**. Available from [https://forums.atariage.com/topic/365456-the-mystery-of-monkey-moon/#findComment-5478249](https://forums.atariage.com/topic/365456-the-mystery-of-monkey-moon/#findComment-5478249)

* Oil Panic by Eric Damain. Availabel from [https://forums.atariage.com/topic/390270-another-gw-adaptation-oil-panic/](https://forums.atariage.com/topic/390270-another-gw-adaptation-oil-panic/)

* Operation Hibernation by Jess Ragan. Available from [https://forums.atariage.com/topic/383365-operation-hibernation-nearing-completion/](https://forums.atariage.com/topic/383365-operation-hibernation-nearing-completion/)

* Pipe Dreams by visrealm. Available from [https://forums.atariage.com/topic/382747-pipe-dreams-clone-for-the-colecovision-and-others-cvbasic/](https://forums.atariage.com/topic/382747-pipe-dreams-clone-for-the-colecovision-and-others-cvbasic/)

* Rogue-like Wip by Skywaffle. Available from [https://forums.atariage.com/topic/372717-colecovision-rogue-like-wip/](https://forums.atariage.com/topic/372717-colecovision-rogue-like-wip/)

* Solar Fox 2 by Jess Ragan. Available from [https://forums.atariage.com/topic/382881-solar-fox-2-is-finished-link-inside/](https://forums.atariage.com/topic/382881-solar-fox-2-is-finished-link-inside/)

* Space Taxi by Eric Damain. Available from [https://forums.atariage.com/topic/388538-hey-taxi/](https://forums.atariage.com/topic/388538-hey-taxi/)

* Sub Hunt by Eric Damain. Demo videos [https://forums.atariage.com/topic/374259-sub-hunt-dev-log-cvbasic/](https://forums.atariage.com/topic/374259-sub-hunt-dev-log-cvbasic/)

* SWOPEM by chalkyw64 (MSX). Available from [https://forums.atariage.com/topic/387521-swopem-a-simple-match3-game-for-msx-and-colecovision/](https://forums.atariage.com/topic/387521-swopem-a-simple-match3-game-for-msx-and-colecovision/)

* Taz by Eric Damain. Demo available from [https://electric-dreams.itch.io/taz](https://electric-dreams.itch.io/taz)

* Warren Cave by Eric Damain. Demo available from [https://forums.atariage.com/topic/389458-a-text-adventure-game-test-cvbasic/](https://forums.atariage.com/topic/389458-a-text-adventure-game-test-cvbasic/)

* Whack'em Smack'em Byron by Jess Ragan. Available from [https://forums.atariage.com/topic/364885-whack-em-smack-em-byron-dev-log/page/3/#findComment-5483961](https://forums.atariage.com/topic/364885-whack-em-smack-em-byron-dev-log/page/3/#findComment-5483961)

### Supporting the developer

If you find CVBasic useful, please show your appreciation making a donation via Paypal ($9 USD suggested) to b-i+y-u+b-i (at) gmail.com

If you find a bug, please report it to the same email address, and I'll try to look into it. Because lack of time I cannot guarantee it will be corrected.

You can also get my book **Programming Games for Colecovision** including an introductory course to game programming with CVBasic and full examples with source code: Game of Ball, Monkey Moon, Space Raider, Bouncy Cube, and Dungeon Warrior.

The foreword is written by the legendary David R. Megarry, programmer of Zaxxon™ for Colecovision, and creator of the Dungeon!™ Board game.

All the games in the book will compile for **all** the platforms, except Sega Master System and NES/Famicom (because the different video processor, but can be adapted), and Dungeon Warrior cannot compile for Sord M5 and Casio PV2000 because the small 16KB ROM size.

* [Programming Games for Colecovision, paperback, 250 pages](https://www.lulu.com/shop/oscar-toledo-gutierrez/programming-games-for-colecovision/paperback/product-95qvzj8.html?page=1&pageSize=4)
* [Programming Games for Colecovision, hardcover, 250 pages](https://www.lulu.com/shop/oscar-toledo-gutierrez/programming-games-for-colecovision/hardcover/product-84nm767.html?page=1&pageSize=4)
* [Programming Games for Colecovision, PDF ebook, 250 pages](https://nanochess.org/store.html)

The Sega Master System is different enough to deserve its own book:

* [Programming Games for Sega Master System, paperback, 250 pages](https://www.lulu.com/es/shop/oscar-toledo-gutierrez/programming-games-for-sega-master-system/paperback/product-rmq7wk7.html?page=1&pageSize=4)

### Toolkits

Several utilities which can be used with CVBasic have emerged for graphics design, music, and sound effects.
 
* Amy's CVPaint Studio [https://amypurple.github.io/AmysCVPaintStudio/](https://amypurple.github.io/AmysCVPaintStudio/)

* Kamshaft's CV Toolkit, including Sprite Tool, Tile Creator, Sound Creator, and Music Tracker [https://cvaddict.com/tools/](https://cvaddict.com/tools/)


### Acknowledgments

Thanks to the following members of Atariage for contributing valuable suggestions: abeker, acadiel, aotta, ARTRAG, atari2600land, Atarius Maximus, carlsson, chalkyw64, CrazyBoss, drfloyd, gemintronic, Jess Ragan, Kamshaft, Kiwi, pixelboy, Revontuli, SiRioKD, Tarzilla, Tony Cruise, tursilion, unhuman,
    visrealm, wavemotion, and youki.
