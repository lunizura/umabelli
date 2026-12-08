#include "roster.h"
#include "math_util.h"
#include <stdio.h>
#include <string.h>

#define APT(tu, di, sp, mi, me, lo, fr, pa, la, en) \
    { (tu), (di), (sp), (mi), (me), (lo), (fr), (pa), (la), (en) }

#define SB(sp, st, pw, gu, wi) { (sp), (st), (pw), (gu), (wi) }

#define UNQ(nm, bn, fl, spv, acv, hpv, dur, ph) \
    { (nm), (bn), (fl), (spv), (acv), (hpv), (dur), (ph) }

/* All 118 Global trainee cards (Jun 2025 launch through Dec 1, 2026 Mr. C.B. & Twin Turbo). */
const UmaCard GLOBAL_ROSTER[ROSTER_COUNT] = {
    { 100101, "Special Week", "[Special Dreamer]", 3,
      APT('A','G','F','C','A','A','G','A','A','C'), SB(83,88,98,90,91), SB(0,20,0,0,10),
      UNQ("Shooting Star", "", EFF_CUR_SPD_DEC | EFF_ACCEL, 0.25, 0.20, 0.0, 5.0, 2) },
    { 100201, "Silence Suzuka", "[Innocent Silence]", 3,
      APT('A','G','D','A','A','E','A','C','E','G'), SB(101,84,77,100,88), SB(20,0,0,10,0),
      UNQ("The View from the Lead Is Mine!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 100301, "Tokai Teio", "[Peak Joy]", 3,
      APT('A','G','F','E','A','B','D','A','C','E'), SB(90,89,83,92,96), SB(20,10,0,0,0),
      UNQ("Sky-High Teio Step", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100401, "Maruzensky", "[Formula R]", 3,
      APT('A','D','B','A','B','C','A','E','G','G'), SB(96,68,86,100,100), SB(10,0,0,0,20),
      UNQ("Red Shift/LP1211-M", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 100601, "Oguri Cap", "[Starlight Beat]", 3,
      APT('A','B','E','A','A','B','F','A','A','D'), SB(101,66,106,84,93), SB(20,0,10,0,0),
      UNQ("Triumphant Pulse", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 100701, "Gold Ship", "[Red Strife]", 2,
      APT('A','G','G','C','A','A','G','B','B','A'), SB(82,96,100,77,70), SB(0,20,10,0,0),
      UNQ("Anchors Aweigh!", "Warning Shot!", EFF_TGT_SPD, 0.25, 0.0, 0.0, 6.0, 1) },
    { 100801, "Vodka", "[Wild Top Gear]", 2,
      APT('A','G','F','A','A','F','C','B','A','F'), SB(96,61,105,75,88), SB(10,0,20,0,0),
      UNQ("Cut and Drive!", "Xceleration", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100901, "Daiwa Scarlet", "[Peak Blue]", 2,
      APT('A','G','F','A','A','B','A','A','E','G'), SB(84,77,79,95,90), SB(10,0,0,20,0),
      UNQ("Resplendent Red Ace", "Red Ace", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 101001, "Taiki Shuttle", "[Wild Frontier]", 3,
      APT('A','B','A','A','E','G','C','A','E','G'), SB(96,71,98,93,92), SB(20,0,0,0,10),
      UNQ("Shooting for Victory!", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 101101, "Grass Wonder", "[Stone-Piercing Blue]", 2,
      APT('A','G','G','A','B','A','F','A','A','F'), SB(91,70,99,74,91), SB(20,0,10,0,0),
      UNQ("Where There's a Will, There's a Way", "Focused Mind", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101301, "Mejiro McQueen", "[Frontline Elegance]", 3,
      APT('A','E','G','F','A','A','B','A','D','F'), SB(71,111,71,103,94), SB(0,20,0,0,10),
      UNQ("The Duty of Dignity Calls", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 101401, "El Condor Pasa", "[El Numero 1]", 2,
      APT('A','B','F','A','A','B','E','A','A','C'), SB(85,76,80,93,91), SB(20,0,0,0,10),
      UNQ("Victoria por plancha", "Corazon Ardiente", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 3) },
    { 101501, "TM Opera O", "[O Sole Suo!]", 3,
      APT('A','E','G','E','A','A','C','A','A','G'), SB(75,108,75,102,90), SB(0,20,0,0,10),
      UNQ("This Dance Is for Vittoria!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101701, "Symboli Rudolf", "[Emperor's Path]", 3,
      APT('A','G','E','C','A','A','B','A','A','C'), SB(86,91,83,96,94), SB(0,20,0,10,0),
      UNQ("Behold Thine Emperor's Divine Might", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 101801, "Air Groove", "[Empress Road]", 2,
      APT('A','G','C','B','A','E','D','A','A','G'), SB(86,81,81,86,91), SB(10,0,20,0,0),
      UNQ("Blazing Pride", "Empress's Pride", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 102401, "Mayano Top Gun", "[Scramble Zone]", 2,
      APT('A','E','D','D','A','A','A','A','B','B'), SB(73,100,67,95,90), SB(0,20,0,10,0),
      UNQ("Flashy Landing", "1st Place Kiss", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 102701, "Mejiro Ryan", "[Down the Line]", 1,
      APT('A','G','E','C','A','B','F','A','A','F'), SB(87,66,95,71,81), SB(0,0,20,0,10),
      UNQ("Let's Pump Some Iron!", "Feel the Burn!", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 103001, "Rice Shower", "[Rosy Dreams]", 3,
      APT('A','G','E','C','A','A','B','A','C','G'), SB(71,117,70,102,90), SB(0,10,0,20,0),
      UNQ("Blue Rose Closer", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 103201, "Agnes Tachyon", "[tach-nology]", 1,
      APT('A','G','G','D','A','B','E','A','B','F'), SB(82,76,76,79,87), SB(20,0,0,10,0),
      UNQ("U=ma2", "Introduction to Physiology", EFF_REC_HP | EFF_TGT_SPD, 0.25, 0.0, 0.055, 5.0, 1) },
    { 103501, "Winning Ticket", "[Get to Winning!]", 1,
      APT('A','G','G','F','A','B','G','B','A','G'), SB(87,68,91,74,80), SB(0,10,20,0,0),
      UNQ("Our Ticket to Win!", "V Is for Victory!", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104101, "Sakura Bakushin O", "[Blossom in Learning]", 1,
      APT('A','G','A','B','G','G','A','A','F','G'), SB(87,54,93,85,81), SB(20,0,0,0,10),
      UNQ("Genius x Bakushin = Victory", "Class Rep + Speed = Bakushin", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 104501, "Super Creek", "[Murmuring Stream]", 2,
      APT('A','G','G','G','A','A','D','A','B','G'), SB(65,100,71,100,89), SB(0,10,0,0,20),
      UNQ("Pure Heart", "Clear Heart", EFF_REC_HP, 0.0, 0.0, 0.075, 0.0, 1) },
    { 105201, "Haru Urara", "[Bestest Prize]", 1,
      APT('G','A','A','B','G','G','G','G','A','B'), SB(83,58,89,86,84), SB(0,0,10,20,0),
      UNQ("Super-Duper Climax", "Super-Duper Stoked", EFF_REC_HP, 0.0, 0.0, 0.055, 0.0, 2) },
    { 105601, "Matikanefukukitaru", "[Rising Fortune]", 1,
      APT('A','F','F','C','A','A','G','B','A','F'), SB(77,81,88,81,73), SB(0,20,10,0,0),
      UNQ("I See Victory in My Future!", "Luck Be with Me!", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 106001, "Nice Nature", "[Poinsettia Ribbon]", 1,
      APT('A','G','G','C','A','A','F','B','A','D'), SB(86,72,89,69,84), SB(0,0,20,0,10),
      UNQ("Just a Little Farther!", "I Can Win Sometimes, Right?", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106101, "King Halo", "[King of Emeralds]", 1,
      APT('A','G','A','B','B','C','G','B','A','D'), SB(87,60,93,73,87), SB(0,0,20,10,0),
      UNQ("Prideful King", "Call Me King", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 102601, "Mihono Bourbon", "[MB-19890425]", 3,
      APT('A','G','C','B','A','B','A','E','G','G'), SB(96,72,92,102,88), SB(0,20,10,0,0),
      UNQ("G00 1st. Foo;", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102301, "Biwa Hayahide", "[pf. Winning Equation...]", 3,
      APT('A','F','F','C','A','A','E','A','B','E'), SB(85,93,82,93,97), SB(0,0,0,10,20),
      UNQ("Win Q.E.D.", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100302, "Tokai Teio", "[Beyond the Horizon]", 3,
      APT('A','G','F','E','A','B','D','A','C','E'), SB(89,102,80,86,93), SB(10,10,0,10,0),
      UNQ("Certain Victory", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 101302, "Mejiro McQueen", "[End of the Skies]", 3,
      APT('A','E','G','F','A','A','B','A','D','F'), SB(74,110,72,108,86), SB(0,10,10,0,10),
      UNQ("Legacy of the Strong", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 103801, "Curren Chan", "[Fille Eclair]", 3,
      APT('A','F','A','D','G','G','B','A','E','G'), SB(97,58,107,91,97), SB(10,0,20,0,0),
      UNQ("#LookatCurren", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 1) },
    { 105001, "Narita Taishin", "[Nevertheless]", 3,
      APT('A','G','F','D','A','A','G','F','B','A'), SB(96,82,99,79,94), SB(10,0,0,20,0),
      UNQ("Nemesis", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104601, "Smart Falcon", "[LOVE 4EVER]", 3,
      APT('E','A','B','A','A','E','A','D','G','G'), SB(94,85,85,100,86), SB(20,0,10,0,0),
      UNQ("SPARKLY STARDOM", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 1) },
    { 101601, "Narita Brian", "[Maverick]", 3,
      APT('A','G','F','B','A','A','G','A','A','D'), SB(93,89,100,89,79), SB(10,20,0,0,0),
      UNQ("Shadow Break", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 101802, "Air Groove", "[Quercus Civilis]", 3,
      APT('A','G','C','B','A','E','D','A','A','G'), SB(94,82,91,88,95), SB(10,0,10,10,0),
      UNQ("Eternal Moments", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 102402, "Mayano Top Gun", "[Sunlight Bouquet]", 3,
      APT('A','E','D','D','A','A','A','A','B','B'), SB(83,100,82,90,95), SB(10,10,0,0,10),
      UNQ("Flowery Maneuver", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 102001, "Seiun Sky", "[Reeling in the Big One]", 3,
      APT('A','G','G','C','A','A','A','B','D','E'), SB(98,98,88,83,83), SB(0,10,0,0,20),
      UNQ("Angling and Scheming", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 101201, "Hishi Amazon", "[Azure Amazon]", 3,
      APT('A','E','D','A','A','B','G','B','C','A'), SB(93,84,105,82,86), SB(0,0,20,10,0),
      UNQ("You and Me! One-on-One!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101102, "Grass Wonder", "[Saintly Jade Cleric]", 3,
      APT('A','G','G','A','B','A','F','A','A','F'), SB(91,83,97,79,100), SB(0,15,0,0,15),
      UNQ("Superior Heal", "", EFF_REC_HP, 0.0, 0.0, 0.055, 0.0, 1) },
    { 101402, "El Condor Pasa", "[Kukulkan Warrior]", 3,
      APT('A','B','F','A','A','B','E','A','A','C'), SB(100,75,91,97,87), SB(15,0,0,15,0),
      UNQ("Condor's Fury", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 100501, "Fuji Kiseki", "[Shooting Star Revue]", 3,
      APT('A','F','B','A','B','E','C','A','C','G'), SB(96,88,97,82,87), SB(0,0,20,0,10),
      UNQ("Lights of Vaudeville", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 104001, "Gold City", "[Authentic / 1928]", 3,
      APT('A','D','F','A','B','B','F','A','A','F'), SB(89,92,94,92,83), SB(0,0,10,20,0),
      UNQ("KEEP IT REAL.", "", EFF_ACCEL, 0.0, 0.30, 0.0, 6.0, 2) },
    { 100102, "Special Week", "[Hopp'n Happy Heart]", 3,
      APT('A','G','F','C','A','A','G','A','A','C'), SB(77,90,103,98,82), SB(0,10,10,10,0),
      UNQ("Dazzl'n Diver", "", EFF_REC_HP, 0.0, 0.0, 0.055, 0.0, 1) },
    { 100402, "Maruzensky", "[Hot Summer Night]", 3,
      APT('A','D','B','A','B','C','A','E','G','G'), SB(100,69,93,87,101), SB(15,0,0,0,15),
      UNQ("A Kiss for Courage", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 1) },
    { 105801, "Meisho Doto", "[Turbulent Blue]", 3,
      APT('A','E','G','F','A','A','F','A','B','E'), SB(93,95,85,96,81), SB(0,20,0,10,0),
      UNQ("I Never Goof Up!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103701, "Eishin Flash", "[Meisterschaft]", 3,
      APT('A','G','G','F','A','A','G','B','A','C'), SB(100,83,93,82,92), SB(0,0,10,0,20),
      UNQ("Schwarzes Schwert", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 105602, "Matikanefukukitaru", "[Lucky Tidings]", 3,
      APT('A','F','F','C','A','A','G','B','A','F'), SB(87,100,94,94,75), SB(0,10,0,10,10),
      UNQ("Bountiful Harvest", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102801, "Hishi Akebono", "[Buono Alla Moda]", 3,
      APT('A','F','A','B','F','G','B','A','C','G'), SB(99,60,108,91,92), SB(0,0,20,10,0),
      UNQ("YUMMY SPEED!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 1) },
    { 101901, "Agnes Digital", "[Full-Color Fangirling]", 3,
      APT('A','A','F','A','A','G','G','A','A','B'), SB(85,91,83,100,91), SB(8,8,7,0,7),
      UNQ("OMG! The Final Sprint!", "", EFF_TGT_SPD | EFF_LANE, 0.35, 0.0, 0.0, 5.0, 2) },
    { 103002, "Rice Shower", "[Vampire Makeover!]", 3,
      APT('A','G','E','C','A','A','B','A','C','G'), SB(76,121,67,97,89), SB(0,15,15,0,0),
      UNQ("Every Rose Has Its Fangs", "", EFF_REC_HP | EFF_OPP_DEBUFF_HP | EFF_TGT_SPD, 0.20, 0.0, 0.055, 5.0, 1) },
    { 104502, "Super Creek", "[Chiffon-Wrapped Mummy]", 3,
      APT('A','G','G','G','A','A','D','A','B','G'), SB(74,106,75,98,97), SB(14,8,0,8,0),
      UNQ("Give Mummy a Hug", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103901, "Kawakami Princess", "[Princess of Pink]", 3,
      APT('A','G','D','B','A','F','G','C','A','D'), SB(100,71,107,82,90), SB(0,0,10,20,0),
      UNQ("A Princess Must Seize Victory!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102501, "Manhattan Cafe", "[Creeping Shadow]", 3,
      APT('A','G','G','F','B','A','G','C','A','C'), SB(83,98,94,86,89), SB(0,30,0,0,0),
      UNQ("Chasing After You", "", EFF_TGT_SPD | EFF_OPP_DEBUFF_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 101702, "Symboli Rudolf", "[Archer by Moonlight]", 3,
      APT('A','G','E','C','A','A','B','A','A','C'), SB(83,87,90,90,100), SB(8,14,0,0,8),
      UNQ("Arrows Whistle, Shadows Disperse", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 104002, "Gold City", "[Autumn Cosmos]", 3,
      APT('A','D','F','A','B','B','F','A','A','F'), SB(86,98,86,98,82), SB(8,0,8,0,14),
      UNQ("Dancing in the Leaves", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 104801, "Tosen Jordan", "[Jokester Vibes]", 3,
      APT('A','G','G','F','A','B','C','A','B','G'), SB(89,98,75,101,87), SB(10,0,10,10,0),
      UNQ("Pop & Polish", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 105901, "Mejiro Dober", "[Off the Line]", 3,
      APT('A','G','E','A','A','F','C','B','A','G'), SB(96,85,97,75,97), SB(10,0,0,0,20),
      UNQ("Moving Past, and Beyond", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 100602, "Oguri Cap", "[Ashen Miracle]", 3,
      APT('A','B','E','A','A','B','F','A','A','D'), SB(94,91,111,76,78), SB(15,15,0,0,0),
      UNQ("Festive Miracle", "", EFF_TGT_SPD | EFF_ACCEL | EFF_REC_HP, 0.25, 0.30, 0.035, 5.0, 3) },
    { 102302, "Biwa Hayahide", "[Rouge Caroler]", 3,
      APT('A','F','F','C','A','A','E','A','B','E'), SB(83,99,76,96,96), SB(0,12,12,0,6),
      UNQ("Presents from X", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 102201, "Fine Motion", "[Noble Seamair]", 3,
      APT('A','G','F','A','A','C','D','A','E','C'), SB(96,84,95,88,87), SB(0,0,15,0,15),
      UNQ("Fairy Tale", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 1) },
    { 102101, "Tamamo Cross", "[Fast as Lightning]", 3,
      APT('A','F','G','E','A','A','G','A','A','A'), SB(83,95,105,83,84), SB(0,20,10,0,0),
      UNQ("White Lightning Comin' Through!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 101502, "TM Opera O", "[New Year, Same Radiance!]", 3,
      APT('A','E','G','E','A','A','C','A','A','G'), SB(87,102,74,88,99), SB(14,8,0,0,8),
      UNQ("Barcarole of Blessings", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 105202, "Haru Urara", "[New Year New Urara!]", 3,
      APT('G','A','A','A','G','G','G','G','A','B'), SB(94,54,106,98,98), SB(0,0,20,10,0),
      UNQ("114th Time's the Charm", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106901, "Sakura Chiyono O", "[Strength in Full Bloom]", 3,
      APT('A','G','E','A','A','E','B','A','F','G'), SB(93,96,78,93,90), SB(10,0,0,10,10),
      UNQ("Ambition to Surpass the Sakura", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102602, "Mihono Bourbon", "[CODE: ICING]", 3,
      APT('A','G','C','B','A','B','A','E','G','G'), SB(100,68,92,96,94), SB(10,10,10,0,0),
      UNQ("Operation Cacao", "", EFF_TGT_SPD | EFF_REC_HP, 0.25, 0.0, 0.035, 5.0, 1) },
    { 103702, "Eishin Flash", "[Precise Chocolatier]", 3,
      APT('A','G','G','F','A','A','G','B','A','C'), SB(94,88,84,82,102), SB(0,8,8,0,14),
      UNQ("Guten Appetit", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 107101, "Mejiro Ardan", "[Crystalline]", 3,
      APT('A','F','E','B','A','D','C','A','D','G'), SB(92,89,89,80,100), SB(10,0,0,0,20),
      UNQ("A Lifelong Dream, A Moment's Flight", "", EFF_TGT_SPD | EFF_SELF_HP, 0.45, 0.0, -0.010, 5.0, 3) },
    { 103301, "Admire Vega", "[Starry Nocturne]", 3,
      APT('A','G','F','C','A','C','G','G','B','A'), SB(96,79,108,69,98), SB(10,0,20,0,0),
      UNQ("Shooting Star of Dioskouroi", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106201, "Matikanetannhauser", "[Clippety-Tippety-Clop]", 2,
      APT('A','G','G','D','A','A','F','A','A','E'), SB(79,91,82,88,85), SB(0,20,0,10,0),
      UNQ("Go, Go, Mun!", "Ready, Go!", EFF_REC_HP | EFF_TGT_SPD, 0.25, 0.0, 0.055, 5.0, 1) },
    { 106801, "Kitasan Black", "[Gilded Shrine to Glory]", 3,
      APT('A','G','E','C','A','A','A','B','C','G'), SB(97,100,79,86,88), SB(20,10,0,0,0),
      UNQ("Victory Cheer!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 106701, "Satono Diamond", "[Natural Brilliance]", 3,
      APT('A','G','G','C','A','A','G','B','A','D'), SB(91,88,93,83,95), SB(0,15,0,0,15),
      UNQ("Eternal Encompassing Shine", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 107401, "Mejiro Bright", "[Brunissage Line]", 3,
      APT('A','G','F','C','A','A','G','D','A','A'), SB(89,107,87,75,92), SB(0,14,0,8,8),
      UNQ("Lovely Spring Breeze", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 6.0, 2) },
    { 100502, "Fuji Kiseki", "[Succes Etoile]", 3,
      APT('A','F','B','A','B','E','C','A','C','G'), SB(98,77,102,78,95), SB(8,0,14,0,8),
      UNQ("Ravissant", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102002, "Seiun Sky", "[Soiree des Chatons]", 3,
      APT('A','G','G','C','A','A','A','B','D','E'), SB(101,89,84,88,88), SB(8,0,8,14,0),
      UNQ("Break It Down!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 105101, "Nishino Flower", "[Layered Petals]", 3,
      APT('A','F','A','A','E','G','F','A','A','G'), SB(93,81,95,86,95), SB(15,0,15,0,0),
      UNQ("Budding Blossom", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 107201, "Yaeno Muteki", "[Blazed Head, Covered Fists]", 3,
      APT('A','E','G','B','A','E','F','A','A','G'), SB(92,81,97,97,83), SB(0,0,20,10,0),
      UNQ("Peerless Dance of Flowering Flames", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106002, "Nice Nature", "[Run & Win]", 3,
      APT('A','G','G','C','A','A','F','B','A','D'), SB(86,86,94,86,98), SB(0,10,10,0,10),
      UNQ("Go Go Goal!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 106102, "King Halo", "[Cheerleader in Noble White]", 3,
      APT('A','G','A','B','B','C','G','B','A','D'), SB(100,62,110,89,89), SB(10,0,10,10,0),
      UNQ("Louder! Tracen Cheer!", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 103101, "Ines Fujin", "[Always Electrifying]", 3,
      APT('A','G','G','A','A','C','A','C','G','G'), SB(100,96,72,98,84), SB(15,0,0,15,0),
      UNQ("All Charged! It's Go Time!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106401, "Mejiro Palmer", "[Line Breakthrough]", 3,
      APT('A','G','G','F','A','A','A','E','F','G'), SB(92,103,76,91,88), SB(10,10,0,10,0),
      UNQ("Keep Pushing Ahead", "", EFF_REC_HP | EFF_TGT_SPD, 0.25, 0.0, 0.035, 5.0, 1) },
    { 102202, "Fine Motion", "[Titania]", 3,
      APT('A','G','F','A','A','C','D','A','E','C'), SB(89,78,89,94,100), SB(0,0,0,10,20),
      UNQ("Best Day Ever", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103802, "Curren Chan", "[Ma Cherie of the New Moon]", 3,
      APT('A','F','A','D','G','G','B','A','E','G'), SB(100,54,109,85,102), SB(10,0,10,0,10),
      UNQ("One True Color", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103401, "Inari One", "[Edomurasaki]", 3,
      APT('A','A','F','B','A','A','G','B','B','A'), SB(88,100,109,74,79), SB(0,10,20,0,0),
      UNQ("Now We're Cruisin'!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104401, "Sweep Tosho", "[Platanus Witch]", 3,
      APT('A','G','E','A','A','D','G','G','A','A'), SB(101,85,110,65,89), SB(10,0,20,0,0),
      UNQ("Victory belongs to me-Strelitzia!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101002, "Taiki Shuttle", "[Bubblegum Memories]", 3,
      APT('A','B','A','A','E','G','C','A','E','G'), SB(102,71,107,92,78), SB(0,0,30,0,0),
      UNQ("Joyful Voyage!", "", EFF_TGT_SPD | EFF_CUR_SPD_DEC, 0.35, 0.0, 0.0, 5.0, 1) },
    { 105902, "Mejiro Dober", "[Sapphire Sojourn]", 3,
      APT('A','G','E','A','A','F','C','B','A','G'), SB(94,78,92,86,100), SB(20,0,0,0,10),
      UNQ("Wherever This Wonder Leads", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 103601, "Air Shakur", "[unsigned]", 3,
      APT('A','G','G','E','A','A','G','C','A','A'), SB(99,85,95,69,102), SB(0,0,0,0,30),
      UNQ("trigger:BEAT", "", EFF_TGT_SPD | EFF_LANE, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100103, "Special Week", "[Ruler of Japan]", 3,
      APT('A','G','F','C','A','A','G','A','A','C'), SB(96,82,94,82,96), SB(10,10,0,0,10),
      UNQ("Dreams Donned with Pride!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100702, "Gold Ship", "[RUN! RUIN! LAUNCHER!]", 3,
      APT('A','G','G','C','A','A','G','B','B','A'), SB(79,93,112,73,93), SB(0,0,20,0,10),
      UNQ("564 Escapades", "", EFF_TGT_SPD | EFF_RAND_2_GOLD, 0.25, 0.0, 0.0, 5.0, 1) },
    { 101303, "Mejiro McQueen", "[Fair Lady of the Waves]", 3,
      APT('A','E','G','F','A','A','B','A','D','F'), SB(82,85,82,113,88), SB(8,8,0,0,14),
      UNQ("Your Smile Sparkles as the Waves", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 105301, "Bamboo Memory", "[Iron Ambition]", 3,
      APT('A','D','A','A','C','G','G','E','A','C'), SB(98,74,104,92,82), SB(10,0,10,10,0),
      UNQ("Red-Hot Discipline!", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 109801, "Copano Rickey", "[Eightfold Fortune]", 3,
      APT('F','A','C','A','A','G','A','A','C','G'), SB(93,87,93,87,90), SB(0,0,10,0,20),
      UNQ("Luck Runs My Way", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 104602, "Smart Falcon", "[Twilight Triumph]", 3,
      APT('E','A','B','A','A','E','A','D','G','G'), SB(99,82,82,104,83), SB(20,0,0,10,0),
      UNQ("alpha-star*", "", EFF_TGT_SPD | EFF_REC_HP, 0.25, 0.0, 0.035, 5.0, 2) },
    { 103502, "Winning Ticket", "[Dream Deliverer]", 3,
      APT('A','G','G','F','A','B','G','B','A','G'), SB(101,73,109,87,80), SB(8,0,14,8,0),
      UNQ("Ticket to Your Dreams!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 105002, "Narita Taishin", "[Difference Engineer]", 3,
      APT('A','G','F','D','A','A','G','F','B','A'), SB(90,84,93,82,101), SB(0,8,0,8,14),
      UNQ("Hephaestus", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 102901, "Yukino Bijin", "[Darl'n Snowflake]", 3,
      APT('A','B','D','A','A','E','C','A','F','G'), SB(95,86,83,95,91), SB(10,0,0,20,0),
      UNQ("Snow Bright, Snow Flight", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104201, "Seeking the Pearl", "[Rocket Star]", 3,
      APT('A','F','A','A','E','G','C','A','A','B'), SB(99,65,104,93,89), SB(10,0,0,0,20),
      UNQ("I'm Possible!", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 101902, "Agnes Digital", "[Fanatic Jiangshi]", 3,
      APT('A','A','F','A','A','G','G','A','A','B'), SB(85,91,98,105,71), SB(7,7,8,8,0),
      UNQ("THE MOE AAAA Thanks for My Life", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 105802, "Meisho Doto", "[Dot-o'-Lantern]", 3,
      APT('A','E','G','F','A','A','F','A','B','E'), SB(89,89,75,103,94), SB(0,0,15,0,15),
      UNQ("Spooky, Scary, Happy", "", EFF_TGT_SPD | EFF_OPP_DEBUFF_SPD, 0.30, 0.0, 0.0, 5.0, 2) },
    { 108701, "Aston Machan", "[Flare]", 3,
      APT('A','G','A','B','G','G','A','A','G','G'), SB(99,73,97,98,83), SB(20,0,0,10,0),
      UNQ("Silent Letter", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 107801, "Yamanin Zephyr", "[Fluttertail Spirit]", 3,
      APT('A','D','B','A','A','G','E','A','C','G'), SB(97,83,81,97,92), SB(10,0,0,10,10),
      UNQ("Sunny Breeze", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 102102, "Tamamo Cross", "[Raging Thunder]", 3,
      APT('A','F','G','E','A','A','G','A','A','A'), SB(92,83,94,92,89), SB(14,8,0,8,0),
      UNQ("Lightning Flare", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 103402, "Inari One", "[Golden Dream]", 3,
      APT('A','A','F','B','A','A','G','B','B','A'), SB(95,88,98,78,91), SB(14,0,8,0,8),
      UNQ("Firelight", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104901, "Nakayama Festa", "[Desperate Measures]", 3,
      APT('A','G','G','C','A','B','G','A','A','D'), SB(97,92,99,75,87), SB(10,10,10,0,0),
      UNQ("Laugh at the Odds", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 110001, "Wonder Acute", "[Butterfly Sting]", 3,
      APT('G','A','D','A','A','E','C','A','C','E'), SB(84,82,84,101,99), SB(0,0,0,15,15),
      UNQ("Never Say Never", "", EFF_TGT_SPD | EFF_CUR_SPD_DEC, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100802, "Vodka", "[Fiery Aqua Vitae]", 3,
      APT('A','G','F','A','A','E','C','B','A','F'), SB(98,82,99,81,90), SB(20,0,0,10,0),
      UNQ("Into High Gear!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 100902, "Daiwa Scarlet", "[Nuit Etoilee de Scarlet]", 3,
      APT('A','G','F','B','A','A','A','A','E','G'), SB(88,82,100,98,82), SB(20,0,0,0,10),
      UNQ("Queen's Lumination", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 104701, "Zenno Rob Roy", "[Heroic Author]", 3,
      APT('A','G','G','E','A','A','G','A','A','E'), SB(88,97,91,74,100), SB(0,10,0,0,20),
      UNQ("Raise My Soul's Blade!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101602, "Narita Brian", "[Ravenous Wolf]", 3,
      APT('A','G','F','B','A','A','G','A','A','D'), SB(93,98,82,97,80), SB(10,10,0,10,0),
      UNQ("Free from the Ashes", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 106702, "Satono Diamond", "[Jade's Prosperity]", 3,
      APT('A','G','G','C','A','A','G','B','A','D'), SB(88,95,82,92,93), SB(15,15,0,0,0),
      UNQ("Rain Cloud Bolt", "", EFF_TGT_SPD | EFF_REC_HP, 0.25, 0.0, 0.035, 5.0, 1) },
    { 106802, "Kitasan Black", "[Crane's Ambition]", 3,
      APT('A','G','E','C','A','A','A','B','C','G'), SB(99,85,88,82,96), SB(10,0,10,0,10),
      UNQ("Bring on the Banquet!", "", EFF_CUR_SPD_DEC | EFF_ACCEL, 0.25, 0.20, 0.0, 5.0, 2) },
    { 109901, "Hokko Tarumae", "[Starry Lightship]", 3,
      APT('G','A','F','A','A','E','B','A','G','G'), SB(95,95,78,85,97), SB(10,10,0,0,10),
      UNQ("Shine On, Tomakomai!", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 106501, "Daitaku Helios", "[Fun Party Night]", 3,
      APT('A','G','B','A','B','E','A','A','G','G'), SB(100,89,97,87,77), SB(15,0,15,0,0),
      UNQ("Hands in the Air Like Ya Don't Care!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 1) },
    { 102702, "Mejiro Ryan", "[Marguerite Latte]", 3,
      APT('A','G','E','C','A','B','F','A','A','F'), SB(102,74,100,90,84), SB(20,0,0,0,10),
      UNQ("A Warm Cup for You", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103102, "Ines Fujin", "[Melt Your Heart]", 3,
      APT('A','G','G','A','A','C','A','C','G','G'), SB(102,95,72,85,96), SB(14,0,0,8,8),
      UNQ("Fresh Parlor", "", EFF_TGT_SPD | EFF_REC_HP, 0.25, 0.0, 0.035, 5.0, 1) },
    { 104301, "Shinko Windy", "[Wicked Punk]", 3,
      APT('F','A','C','A','B','G','G','A','B','F'), SB(99,76,107,81,87), SB(10,0,10,10,0),
      UNQ("Ding Dong, Boo!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 3) },
    { 105701, "Mr. C.B.", "[Clear Bliss]", 3,
      APT('A','G','G','B','A','A','G','E','A','A'), SB(101,86,92,83,88), SB(10,10,0,0,10),
      UNQ("Lyrical Journey", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106601, "Twin Turbo", "[Turbo Engine! Full Throttle!]", 1,
      APT('A','F','G','A','A','E','A','G','G','G'), SB(99,71,78,86,66), SB(30,0,0,0,0),
      UNQ("Turbo BLAST!", "Engines LIT!", EFF_TGT_SPD | EFF_SELF_SLOW, 0.15, 0.0, -0.05, 13.0, 1) }
};

/* 14 iconic G1 race courses with exact geometry and SlopePer % hills. */
const CourseSpec G1_COURSES[COURSE_COUNT] = {
    { 10501, "Sprinters Stakes (Nakayama)", 1200, SURF_TURF, 0, 0, 890, 2,
      { {0, 200, -1.5}, {1025, 1135, 2.0} } },
    { 10701, "Takamatsunomiya Kinen (Chukyo)", 1200, SURF_TURF, 0, 0, 788, 2,
      { {100, 875, -1.0}, {875, 975, 2.0} } },
    { 10602, "Yasuda Kinen (Tokyo)", 1600, SURF_TURF, 2, 4, 1075, 3,
      { {325, 400, 2.0}, {450, 700, -1.5}, {1150, 1300, 1.5} } },
    { 10805, "Mile Championship (Kyoto)", 1600, SURF_TURF, 1, 0, 1197, 3,
      { {450, 550, 2.0}, {550, 775, 1.0}, {775, 925, -2.0} } },
    { 10611, "February Stakes (Tokyo)", 1600, SURF_DIRT, 1, 2, 1099, 2,
      { {575, 775, -1.0}, {1100, 1350, 1.5} } },
    { 10708, "Champions Cup (Chukyo)", 1800, SURF_DIRT, 2, 0, 1390, 3,
      { {0, 50, 1.5}, {825, 1425, -1.5}, {1425, 1575, 1.5} } },
    { 11103, "Tokyo Daishoten (Ohi)", 2000, SURF_DIRT, 2, 0, 1614, 0,
      { {0, 0, 0.0} } },
    { 10604, "Tenno Sho Autumn (Tokyo)", 2000, SURF_TURF, 0, 0, 1475, 3,
      { {725, 800, 2.0}, {850, 1100, -1.5}, {1550, 1700, 1.5} } },
    { 10906, "Takarazuka Kinen (Hanshin)", 2200, SURF_TURF, 1, 0, 1844, 4,
      { {0, 290, -1.0}, {295, 420, 2.0}, {1400, 1995, -1.0}, {2000, 2125, 2.0} } },
    { 10606, "Tokyo Yushun / Derby (Tokyo)", 2400, SURF_TURF, 0, 0, 1875, 4,
      { {0, 40, 1.5}, {1125, 1200, 2.0}, {1250, 1500, -1.5}, {1950, 2100, 1.5} } },
    { 10607, "Japan Cup (Tokyo)", 2400, SURF_TURF, 0, 0, 1875, 4,
      { {0, 40, 1.5}, {1125, 1200, 2.0}, {1250, 1500, -1.5}, {1950, 2100, 1.5} } },
    { 10506, "Arima Kinen (Nakayama)", 2500, SURF_TURF, 2, 4, 2190, 4,
      { {621, 731, 2.0}, {825, 1025, 1.5}, {1125, 1525, -1.5}, {2325, 2435, 2.0} } },
    { 10810, "Kikuka Sho (Kyoto)", 3000, SURF_TURF, 3, 5, 2597, 6,
      { {11, 111, 2.0}, {111, 336, 1.0}, {336, 486, -2.0}, {1850, 1950, 2.0}, {1950, 2175, 1.0}, {2175, 2325, -2.0} } },
    { 10811, "Tenno Sho Spring (Kyoto)", 3200, SURF_TURF, 0, 0, 2797, 6,
      { {208, 308, 2.0}, {308, 533, 1.0}, {533, 683, -2.0}, {2050, 2150, 2.0}, {2150, 2375, 1.0}, {2375, 2525, -2.0} } }
};

const BuyableSkill BUYABLE_SKILLS[BUYABLE_SKILL_COUNT] = {
    {  1, "Swinging Maestro",      170, 1, 0, EFF_REC_HP,       0.055, 0.0, 1 },
    {  2, "Corner Recovery",        90, 0, 0, EFF_REC_HP,       0.015, 0.0, 1 },
    {  3, "Breath of Fresh Air",   170, 1, 0, EFF_REC_HP,       0.055, 0.0, 1 },
    {  4, "Professor of Curvature",180, 1, 0, EFF_TGT_SPD,      0.35,  2.4, 1 },
    {  5, "Corner Adept",          100, 0, 0, EFF_TGT_SPD,      0.15,  2.4, 1 },
    {  6, "Groundwork",            110, 0, 0, EFF_ACCEL,        0.20,  3.0, 0 },
    {  7, "No Stopping Me!",       180, 1, 0, EFF_ACCEL,        0.40,  3.0, 2 },
    {  8, "Straightaway Spurt",    110, 0, 0, EFF_ACCEL,        0.20,  0.9, 2 },
    {  9, "Concentration",         140, 1, 1, EFF_NONE,         0.40,  0.0, 0 },
    { 10, "Focus",                  80, 0, 1, EFF_NONE,         0.90,  0.0, 0 },
    { 11, "Self-Control",           90, 0, 1, EFF_NONE,        -3.00,  0.0, 0 },
    { 12, "Homestretch Haste",     100, 0, 0, EFF_TGT_SPD,      0.15,  3.0, 3 },
    { 13, "In Body and Mind",      180, 1, 0, EFF_TGT_SPD,      0.35,  3.0, 3 },
    { 14, "On Your Left!",         180, 1, 0, EFF_ACCEL,        0.40,  1.8, 2 },
    { 15, "Rushing Gale!",         160, 1, 0, EFF_ACCEL,        0.40,  3.0, 1 },
    { 16, "Beeline Burst",         160, 1, 0, EFF_TGT_SPD,      0.35,  2.4, 3 },
    { 17, "Pace Chaser Corners",   100, 0, 0, EFF_TGT_SPD,      0.15,  3.0, 1 },
    { 18, "Front Runner Savvy",     80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 19, "Firm Conditions",        80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 20, "Standard Distance",      80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 21, "Tokyo Racecourse",       80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 22, "Nakayama Racecourse",    80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 23, "Right-Handed",           80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 24, "Lone Wolf",              70, 0, 1, EFF_NONE,        40.00,  0.0, 0 }
};

const SupportCard PRESET_SUPPORTS[SUPPORT_CARD_COUNT] = {
    { "Kitasan Black [SSR]", 0, 1.25, 65 },
    { "Super Creek [SSR]",   1, 1.20, 65 },
    { "Vodka [SSR]",         2, 1.20, 65 },
    { "Haru Urara [SSR]",    3, 1.20, 60 },
    { "Fine Motion [SSR]",   4, 1.25, 65 },
    { "Biko Pegasus [SSR]",  0, 1.20, 60 }
};

int aptitude_rank_value(char grade) {
    switch (grade) {
        case 'S': return 7;
        case 'A': return 6;
        case 'B': return 5;
        case 'C': return 4;
        case 'D': return 3;
        case 'E': return 2;
        case 'F': return 1;
        default:  return 0;
    }
}

int roster_find_index_by_id(int id) {
    int i;
    for (i = 0; i < ROSTER_COUNT; i++) {
        if (GLOBAL_ROSTER[i].id == id) {
            return i;
        }
    }
    return -1;
}

const UmaCard *roster_find_by_id(int id) {
    int idx = roster_find_index_by_id(id);
    return (idx >= 0) ? &GLOBAL_ROSTER[idx] : NULL;
}

char roster_distance_aptitude(const UmaCard *card, DistanceType dist) {
    switch (dist) {
        case DIST_SPRINT: return card->apt.sprint;
        case DIST_MILE:   return card->apt.mile;
        case DIST_MEDIUM: return card->apt.medium;
        case DIST_LONG:   return card->apt.long_dist;
        default:          return 'C';
    }
}

char roster_style_aptitude(const UmaCard *card, RunningStyle style) {
    switch (style) {
        case STYLE_FRONT:   return card->apt.front;
        case STYLE_RUNAWAY: return card->apt.front;
        case STYLE_PACE:    return card->apt.pace;
        case STYLE_LATE:    return card->apt.late;
        case STYLE_END:     return card->apt.end_closer;
        default:            return 'C';
    }
}

RunningStyle roster_best_style(const UmaCard *card) {
    char grades[4];
    int best = 0;
    int i;
    grades[0] = card->apt.front;
    grades[1] = card->apt.pace;
    grades[2] = card->apt.late;
    grades[3] = card->apt.end_closer;
    for (i = 1; i < 4; i++) {
        if (aptitude_rank_value(grades[i]) > aptitude_rank_value(grades[best])) {
            best = i;
        }
    }
    return (RunningStyle)best;
}

DistanceType roster_best_distance(const UmaCard *card) {
    char grades[4];
    int best = 2;
    int i;
    grades[0] = card->apt.sprint;
    grades[1] = card->apt.mile;
    grades[2] = card->apt.medium;
    grades[3] = card->apt.long_dist;
    best = 0;
    for (i = 1; i < 4; i++) {
        if (aptitude_rank_value(grades[i]) > aptitude_rank_value(grades[best])) {
            best = i;
        }
    }
    return (DistanceType)best;
}

const char *style_name(RunningStyle style) {
    switch (style) {
        case STYLE_FRONT:   return "Front";
        case STYLE_PACE:    return "Pace";
        case STYLE_LATE:    return "Late";
        case STYLE_END:     return "End";
        case STYLE_RUNAWAY: return "Runaway";
        default:            return "Pace";
    }
}

const char *mood_name(MoodLevel mood) {
    switch (mood) {
        case MOOD_AWFUL:  return "Awful";
        case MOOD_BAD:    return "Bad";
        case MOOD_NORMAL: return "Normal";
        case MOOD_GOOD:   return "Good";
        case MOOD_GREAT:  return "Great";
        default:          return "Normal";
    }
}

const char *ground_name(GroundCondition g) {
    switch (g) {
        case GROUND_FIRM:  return "Firm";
        case GROUND_GOOD:  return "Good";
        case GROUND_SOFT:  return "Soft";
        case GROUND_HEAVY: return "Heavy";
        default:           return "Firm";
    }
}

const char *surface_name(SurfaceType s) {
    return (s == SURF_DIRT) ? "Dirt" : "Turf";
}

const char *stat_name(int idx) {
    switch (idx) {
        case 0: return "SPD";
        case 1: return "STA";
        case 2: return "PWR";
        case 3: return "GUT";
        case 4: return "WIT";
        default: return "SPD";
    }
}

static void print_roster_row(int num, const UmaCard *u) {
    printf("  %3d | %-22.22s %-24.24s | %d* | %c%c|%c%c%c%c|%c%c%c%c | %3d/%3d/%3d/%3d/%3d\n",
           num, u->name, u->title, u->rarity,
           u->apt.turf, u->apt.dirt,
           u->apt.sprint, u->apt.mile, u->apt.medium, u->apt.long_dist,
           u->apt.front, u->apt.pace, u->apt.late, u->apt.end_closer,
           u->base.spd, u->base.sta, u->base.pwr, u->base.gut, u->base.wit);
}

int roster_browse_and_pick(const UmaCard *custom_uma, int has_custom, UmaCard *out_picked) {
    char query[48];
    int filter_dist = -1;
    int filter_style = -1;
    int filter_rarity = 0;
    int matches[ROSTER_COUNT];
    int match_count = 0;
    int page = 0;
    int page_size = 15;
    int choice;
    int i;

    query[0] = '\0';
    do {
        int total_pages;
        int start, end;
        match_count = 0;
        for (i = 0; i < ROSTER_COUNT; i++) {
            const UmaCard *u = &GLOBAL_ROSTER[i];
            if (query[0] != '\0' && !str_contains_ci(u->name, query) &&
                !str_contains_ci(u->title, query) && !str_contains_ci(u->unique.name, query)) {
                continue;
            }
            if (filter_rarity > 0 && u->rarity != filter_rarity) {
                continue;
            }
            if (filter_dist >= 0 && aptitude_rank_value(roster_distance_aptitude(u, (DistanceType)filter_dist)) < 6) {
                continue;
            }
            if (filter_style >= 0 && aptitude_rank_value(roster_style_aptitude(u, (RunningStyle)filter_style)) < 6) {
                continue;
            }
            matches[match_count++] = i;
        }

        total_pages = (match_count + page_size - 1) / page_size;
        if (total_pages < 1) {
            total_pages = 1;
        }
        if (page >= total_pages) {
            page = total_pages - 1;
        }
        if (page < 0) {
            page = 0;
        }

        printf("\n  === GLOBAL ROSTER BROWSER (Showing %d / %d Cards) ===\n", match_count, ROSTER_COUNT);
        printf("  Filters -> Query: \"%s\" | Rarity: %s | Dist(A+): %d | Style(A+): %d\n",
               query[0] ? query : "ALL",
               filter_rarity == 0 ? "ALL" : (filter_rarity == 3 ? "3*" : (filter_rarity == 2 ? "2*" : "1*")),
               filter_dist, filter_style);
        printf("  #   | Name                   Title                    | *  | TuDi|SpMiMeLo|FrPaLaEn | Base Spd/Sta/Pwr/Gut/Wit\n");
        printf("  ----+-------------------------------------------------+----+--------------------+-------------------------\n");

        start = page * page_size;
        end = start + page_size;
        if (end > match_count) {
            end = match_count;
        }
        for (i = start; i < end; i++) {
            print_roster_row(i + 1, &GLOBAL_ROSTER[matches[i]]);
        }
        if (has_custom && custom_uma != NULL) {
            printf("  %3d | [CUSTOM] %-13.13s %-24.24s | %d* | %c%c|%c%c%c%c|%c%c%c%c | %3d/%3d/%3d/%3d/%3d\n",
                   match_count + 1, custom_uma->name, custom_uma->title, custom_uma->rarity,
                   custom_uma->apt.turf, custom_uma->apt.dirt,
                   custom_uma->apt.sprint, custom_uma->apt.mile, custom_uma->apt.medium, custom_uma->apt.long_dist,
                   custom_uma->apt.front, custom_uma->apt.pace, custom_uma->apt.late, custom_uma->apt.end_closer,
                   custom_uma->base.spd, custom_uma->base.sta, custom_uma->base.pwr, custom_uma->base.gut, custom_uma->base.wit);
        }

        printf("\n  Page %d/%d | [1] Select #  [2] Next Page  [3] Prev Page  [4] Search Name/Skill\n", page + 1, total_pages);
        printf("  [5] Filter Distance(A+)  [6] Filter Style(A+)  [7] Filter Rarity  [8] Reset  [0] Back\n");
        choice = read_int_range("  Choice: ", 0, 8);

        switch (choice) {
            case 1: {
                int max_pick = match_count + (has_custom ? 1 : 0);
                int idx;
                if (max_pick == 0) {
                    printf("  [!] No matching cards.\n");
                    break;
                }
                idx = read_int_range("  Enter card # from list: ", 1, max_pick);
                if (has_custom && idx == match_count + 1) {
                    *out_picked = *custom_uma;
                } else {
                    *out_picked = GLOBAL_ROSTER[matches[idx - 1]];
                }
                printf("  Selected: %s %s (Unique: %s)\n", out_picked->name, out_picked->title, out_picked->unique.name);
                return 1;
            }
            case 2:
                if (page + 1 < total_pages) {
                    page++;
                }
                break;
            case 3:
                if (page > 0) {
                    page--;
                }
                break;
            case 4:
                printf("  Search text (empty to clear): ");
                read_line(query, (int)sizeof(query));
                page = 0;
                break;
            case 5:
                printf("  Distance (-1=All, 0=Sprint, 1=Mile, 2=Medium, 3=Long): ");
                filter_dist = read_int_range("", -1, 3);
                page = 0;
                break;
            case 6:
                printf("  Style (-1=All, 0=Front, 1=Pace, 2=Late, 3=End): ");
                filter_style = read_int_range("", -1, 3);
                page = 0;
                break;
            case 7:
                filter_rarity = read_int_range("  Rarity (0=All, 1=1*, 2=2*, 3=3*): ", 0, 3);
                page = 0;
                break;
            case 8:
                query[0] = '\0';
                filter_dist = -1;
                filter_style = -1;
                filter_rarity = 0;
                page = 0;
                break;
            case 0:
                return 0;
        }
    } while (1);
}

static char read_grade_char(const char *prompt) {
    char buf[16];
    char c;
    do {
        printf("%s", prompt);
        read_line(buf, (int)sizeof(buf));
        c = buf[0];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }
        if (c == 'A' || c == 'B' || c == 'C' || c == 'D' || c == 'E' || c == 'F' || c == 'G') {
            return c;
        }
        printf("  [!] Enter aptitude grade A..G.\n");
    } while (1);
}

void roster_create_custom_uma(UmaCard *out_custom) {
    static char custom_name[48];
    static char custom_title[48];
    int spd, sta, pwr, gut, wit;
    int style_pick;

    printf("\n  === CUSTOM UMA CREATOR (450 Total Base Stat Budget) ===\n");
    read_nonempty_string("  Name: ", custom_name, (int)sizeof(custom_name));
    read_nonempty_string("  Epithet/Title (e.g. [Shadow Sprinter]): ", custom_title, (int)sizeof(custom_title));

    do {
        printf("  Allocate 450 total base stats (50..130 each):\n");
        spd = read_int_range("    Speed   : ", 50, 130);
        sta = read_int_range("    Stamina : ", 50, 130);
        pwr = read_int_range("    Power   : ", 50, 130);
        gut = read_int_range("    Guts    : ", 50, 130);
        wit = 450 - (spd + sta + pwr + gut);
        if (wit < 50 || wit > 130) {
            printf("  [!] Remaining Wit (%d) must be in 50..130. Re-enter.\n", wit);
        } else {
            printf("    Wit     : %d (auto-balanced to 450)\n", wit);
            break;
        }
    } while (1);

    out_custom->id = 999901;
    out_custom->name = custom_name;
    out_custom->title = custom_title;
    out_custom->rarity = 3;
    out_custom->base.spd = spd;
    out_custom->base.sta = sta;
    out_custom->base.pwr = pwr;
    out_custom->base.gut = gut;
    out_custom->base.wit = wit;
    out_custom->growth.spd = 15;
    out_custom->growth.sta = 10;
    out_custom->growth.pwr = 5;
    out_custom->growth.gut = 0;
    out_custom->growth.wit = 0;

    out_custom->apt.turf = read_grade_char("  Turf Aptitude (A..G): ");
    out_custom->apt.dirt = read_grade_char("  Dirt Aptitude (A..G): ");
    out_custom->apt.sprint = read_grade_char("  Sprint Aptitude (A..G): ");
    out_custom->apt.mile = read_grade_char("  Mile Aptitude (A..G): ");
    out_custom->apt.medium = read_grade_char("  Medium Aptitude (A..G): ");
    out_custom->apt.long_dist = read_grade_char("  Long Aptitude (A..G): ");
    out_custom->apt.front = 'B';
    out_custom->apt.pace = 'B';
    out_custom->apt.late = 'B';
    out_custom->apt.end_closer = 'B';

    style_pick = read_int_range("  Primary Running Style (0=Front, 1=Pace, 2=Late, 3=End): ", 0, 3);
    if (style_pick == 0) out_custom->apt.front = 'A';
    else if (style_pick == 1) out_custom->apt.pace = 'A';
    else if (style_pick == 2) out_custom->apt.late = 'A';
    else out_custom->apt.end_closer = 'A';

    out_custom->unique.name = "Custom Overdrive";
    out_custom->unique.base_name = "";
    out_custom->unique.effect_flags = EFF_TGT_SPD;
    out_custom->unique.spd_val = 0.35;
    out_custom->unique.accel_val = 0.0;
    out_custom->unique.hp_val = 0.0;
    out_custom->unique.duration_sec = 5.0;
    out_custom->unique.trigger_phase = 2;

    printf("  Custom Uma '%s %s' saved!\n", out_custom->name, out_custom->title);
}
