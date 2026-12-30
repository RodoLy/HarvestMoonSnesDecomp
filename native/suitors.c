/*
 * suitors.c — the men of the town who can be courted (an improvement, off
 * by default), as the girls are. The plan, and what was found about them:
 * docs/suitors/PLAN.md. Everything here is in a few parts, in this order:
 *
 *   1. Who they are (kSuitors): five men, their pictures, their favourite
 *      things, their lines.
 *   2. Talking and gifts: their hearts.
 *   3. The heart event: once each, someone comes to the farm to ask for
 *      help; the day ends when it is over.
 *   4. The festivals: asking one of them to dance.
 *   5. The proposal: the Blue Feather, shown to him.
 *   6. The wedding: the game's own scene, with him as the bride.
 *   7. Married life: his day on the farm and at home.
 *   8. The children: the game's own counting; the baby is adopted, brought
 *      by the Harvest Sprites.
 *   9. The ending: the game's own, with him as the wife.
 *  10. Every frame: putting it all together.
 *
 * Who he is. Not by the slot or the map (the town's scripts put people in
 * different slots and places): any event slot in use whose picture is one
 * of his sprites. Nobody else uses them, except the carpenter's: the
 * three carpenters share one set, so he is the one whose script is his
 * (the one who says "We are carpenters", on the mountain).
 *
 * Love goes from 0 to 1000 (ten hearts, 100 each, as the Goddess's), in
 * steps of 4, and is kept in the diary (src/save.c) with the heart events
 * and the wedding. What happens in a day is not kept: the diary is written
 * at night, when the day is over.
 *
 * Everything they say is in the game's own text box (textbox.c), in
 * English, as the game's; in Japanese with the Japanese ROM (japanese.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ppu.h"
#include "mods.h"
#include "hm_decomp.h"
#include "hm_ram.h"
#include "hm_vars.h"
#include "native.h"
#include "config.h"
#include "host.h"
#include "textbox.h"
#include "ui.h"
#include "saveload.h"
#include "suitors.h"
#include "wife.h"

extern Ppu *g_ppu;

#define SALE_TABLE 0x81A094            /* per item 3 bytes: its text, then the money */
#define SLOTS      0x0B586u            /* the event slots: $7E:B586 + $40 x n (fields: SLOT_*) */
#define SLOT_AT(n) (SLOTS + 0x40u * (uint32_t)(n))
enum {
  SLOT_COUNT = 0x20,
  LOVE = 0x03FF, TALKED = 0x0400, GIFTED = 0x0800, DANCED = 0x1000,   /* a suitor's word (g_hm_suitor) */
  GAME_HEARD = 0x2000, STARRED = 0x4000,                             /* (the day's marks: not in the diary) */
  MOST_LOVE = 1000,
  TALK_LOVE = 4,                       /* the first talk of the day */
  FAVOURITE_LOVE = 120,                /* a favourite, given */
  DISLIKED_LOVE = -52,
  PLAIN_LOVE = 4,                      /* a thing that sells for nothing */
  DANCE_LOVE = 80,
  STAR_LOVE = 30,                      /* the Star Night, as the girl of the place gets */
  STAR_HINT_LOVE = 300,                /* enough to say where he will be */
  EVENT_LOVE = 500,                    /* five hearts: his heart event */
  /* love moves in steps of 4: the diary keeps it as love / 4 (src/save.c) */
  CARRIED = 2, SHIPPED = 8,            /* a map object's state: in the hands; taken away */
  IT_FLOWER = 0x19,
};
enum { DISLIKED, PLAIN, FINE, FAVOURITE };
#define COUNT(a) (int)(sizeof (a) / sizeof (a)[0])

/* g_hm_suitor_wed (hm_decomp.h): who, engaged, married, nights left */
enum { WED_WHO = 0x07, WED_ENGAGED = 0x08, WED_MARRIED = 0x10, WED_NIGHTS_SHIFT = 5 };

/* ── 1. Who they are ──────────────────────────────────────────────────── */

/* His heart event: who comes to the farm and what they say, where he is
 * found and what he says there, a choice, and what is said the next day. */
typedef struct {
  int messenger;                       /* the one who comes (a front picture) */
  const char *call;                    /* what they say at the farm */
  int map_from, map_to, x, y;          /* where he is found (the maps of the seasons) */
  int pose;                            /* 0 front, 1 back, 2 side */
  const char *scene;                   /* what he says when the player comes */
  const char *question, *opt[2];       /* the choice (none when question is NULL) */
  const char *answer[2];               /* what he says to each */
  int love[2];                         /* and what each is worth */
  const char *flower;                  /* holding a Flower: said instead, worth love[0] + 100 */
  const char *next_day;                /* the next morning, on the farm */
} HeartEvent;

typedef struct {
  const char *name;                    /* in the pause menu's hearts */
  int sprite_from, sprite_to;          /* his pictures, all of them; nobody else uses them, */
  int script_from, script_to;          /* except the carpenters: then only this script's slot ($B3) */
  int front, back, side;               /* the first of two frames each; the side looks left */
  uint32_t face;                       /* his head and shoulders in the ROM (the pause menu):
                                        * his front frame from one row of tiles up, as
                                        * the men are drawn smaller than the girls, 16 x 24,
                                        * and a frame's own first 16 x 16 is his chin down */
  uint8_t favourites[4], disliked[6];  /* item numbers, 0 ends the list */
  const char *talk[4][2];              /* by how much he likes the player: two lines each */
  const char *gift[4][4];              /* by how much he likes the player, and the thing */
  HeartEvent event;
} Suitor;

static const Suitor kSuitors[HM_SUITORS] = {
  { "Visitor",                          /* Eve's fan, in the bar at night (text $120) */
    0x269, 0x26F, 0, 0, 0x269, 0x26B, 0x26D, 0x07CBC0,
    { 0x03, 0x07, 0x06 },              /* Wild Grapes, Fish, Cake */
    { 0x02, 0x09, 0x0A, 0x0B, 0x0C },  /* Poison Mushroom, the weeds */
    { { "Good evening. I come here every night to hear Eve sing.",
        "Oh, it's you, the farmer. Busy day?" },
      { "Back again? Sit down, the night is young.",
        "You smell like fresh hay. I don't mind it." },
      { "I was hoping you'd come in tonight.",
        "Funny... I've stopped watching the stage since you started coming." },
      { "Eve sings, but I only hear you talking.",
        "Every night I wait for that door to open, and for it to be you." } },
    { { "Weeds? Is that a joke?", "For me? Uh, thanks.", "Hey, that's nice of you.", "No way! This is my favourite!" },
      { "...You know I don't like that.", "Thanks. I'll take it home.", "You always bring something good.", "My favourite! You remembered!" },
      { "That hurts, coming from you.", "Thanks. It's the thought that counts.", "I'll keep it. Not because of what it is, because of who.", "You know me better than anyone in this town." },
      { "I'll pretend you didn't give me that.", "Anything from you makes my night.", "You spoil me, you know that?", "This... I think I love you." } },
    { 0x244,
      "Excuse me! My regular fan didn't come to the bar last night, and he never misses a night. Could you look for him? I'm worried.",
      0x10, 0x13, 648, 432, 1,
      "Oh! You found me. I came up to the lake to write... a song. It isn't for Eve. It's for you. Will you let me sing it for you, from now on?",
      "Will you let him?", { "Yes", "No" },
      { "Then I'll come by the farm instead of the bar. Every night.", "...I see. I'll keep it, anyway. Maybe someday." },
      { 200, -40 }, NULL,
      "There's a folded paper under the door: the words of a song, and your name at the top." } },

  { "Carpenter",                        /* the one by the house, on the mountain (text $128) */
    0x25A, 0x264, 0xEE81, 0xEEA6, 0x25A, 0x25C, 0x25E, 0x07C200,
    { 0x17, 0x10, 0x01 },              /* Large Milk, Corn, Mushroom */
    { 0x02, 0x19, 0x58, 0x59, 0x5A },  /* Poison Mushroom, Flower, the perfumes */
    { { "Need a bigger house? My brothers and I can build it.",
        "Mind the saw. It doesn't care who you are." },
      { "Ah, the farmer. Your fences holding up?",
        "Wood's like people. Treat it right and it lasts." },
      { "I made a little stool from the last of the oak. It's yours, if you want it.",
        "My brothers say I talk about you too much. They're right." },
      { "Every house I build, I think: would you like living here?",
        "I'd build you anything. Starting with a reason to stay." } },
    { { "What am I supposed to do with that?", "Thanks. That'll do.", "Now that's useful. Thanks.", "Ha! Just what a working man needs!" },
      { "Hm. Not my kind of thing.", "Thanks, I'll share it with my brothers.", "You've got a good eye.", "You remembered! Thanks a lot." },
      { "I'll take it... because it's from you.", "Anything from your hands is good enough for me.", "You always know what I need.", "You make a tired man very happy." },
      { "Even that looks nice when you hold it.", "I'll keep it on the workbench, where I can see it.", "You spoil me, farmer.", "I don't need gifts. I only need you. But thanks!" } },
    { 0x25A,
      "Hey, farmer! My brother went up to cut wood this morning and hasn't come down. Could you go look in the woods? I have to stay with the job.",
      0x10, 0x13, 100, 172, 0,
      "Ow... I slipped under the logs and twisted my ankle. I was starting to think nobody would come. Thanks. Lean on you? Just to get down the mountain.",
      "What do you say?", { "Thank him", "Stay a while" },
      { "No, thank YOU. I'll make it up to you, I promise.", "...You'd stay? Then let's sit a bit. The woods are nice with you here." },
      { 120, 200 }, NULL,
      "By the door there's a small oak stool, and a note: \"So you can rest. You work harder than we do.\"" } },

  { "Ann's dad",                        /* the tool shop's owner: a widower */
    0x296, 0x29C, 0, 0, 0x296, 0x298, 0x29A, 0x080A00,
    { 0x12, 0x14, 0x18 },              /* Potato, Egg, Herb */
    { 0x02, 0x09, 0x0A, 0x0B, 0x0C },  /* Poison Mushroom, the weeds */
    { { "Welcome! A good tool is half the work done.",
        "Ann's in the back, if you're looking for her." },
      { "Keep your hoe sharp and your back straight.",
        "Since my wife passed, it's been just Ann and me. It's quiet." },
      { "Ann says I hum when you come in. I don't hum.",
        "I keep forgetting to close the shop when you're here." },
      { "I thought I was done with all this. Then you walked in.",
        "Ann says I should tell you how I feel. So... I'm telling you." } },
    { { "That's... not something I'd sell.", "Oh, thank you.", "Well, now. That's kind.", "You know what I like! Thank you!" },
      { "Hm. Let's not do that again.", "Thanks. Ann and I will have it for supper.", "That's very thoughtful of you.", "Ha! You know me well." },
      { "From you I'll take even that.", "It's not the gift. It's that you thought of me.", "You make this old shop feel brighter.", "My wife used to bring me these. You remind me of happy days." },
      { "I'll smile anyway, because it's you.", "Everything you bring, I keep.", "You're too good to me.", "You've given me more than this. You've given me a reason." } },
    { 0x226,
      "Have you seen my dad? He went out this morning and hasn't come back. That's not like him at all...",
      0x04, 0x07, 432, 172, 1,
      "Oh... it's you. This is my wife's grave. I come every Sunday; Ann doesn't know. I was telling her about you. I think she would have liked you.",
      "What will you do?", { "Stay with him", "Leave" },
      { "...Thank you. It's easier to talk to her with you here.", "Of course. I'll stay a little longer." },
      { 120, 0 },
      "You lay your Flower beside his. He looks at it for a long time. \"...She loved these. Thank you.\"",
      "My dad came home happy yesterday... humming, even. Do you know why?" } },

  { "Shipper",                          /* the one in the vest, in charge of shipping */
    0x270, 0x275, 0, 0, 0x270, 0x272, 0x274, 0x07D340,
    { 0x11, 0x04, 0x17 },              /* Tomato, Tropical Fruit, Large Milk */
    { 0x02, 0x09, 0x0A, 0x0B, 0x0C },  /* Poison Mushroom, the weeds */
    { { "Put it in the box before five and we'll pick it up. Simple!",
        "You can't use the tool when you're worn out. Rest a little." },
      { "Your box gets heavier every day. Nice work.",
        "I carry crates all day. Talking to you is the easy part." },
      { "I always save your farm for last. So I can stay a little longer.",
        "My trainee asked why I'm smiling so much. I didn't tell him." },
      { "I'd carry anything for you. Even my own heart, if you asked.",
        "Every evening I hope there's a note in your box. For me." } },
    { { "I ship stuff, I don't eat weeds.", "Oh, for me? Thanks.", "Nice! That's a good one.", "No way! My favourite! Thanks!" },
      { "Uh... I'll pass that on to someone else.", "Thanks. I'll have it on my break.", "You always pick the good ones.", "You remembered! I'm so happy!" },
      { "Ha, even that, if it's from you.", "From you? I'll treasure it.", "Careful, I could get used to this.", "You're the best thing on my whole route." },
      { "I'll take it. I'd take anything you gave me.", "I'll keep it in my bag, close by.", "You make every day feel like a festival.", "I love it. And... I love you." } },
    { 0x276,
      "Help! My boss lost the bag with the day's payments, and if it doesn't turn up he's in big trouble! He's looking in town. Please!",
      0x04, 0x07, 488, 282, 0,
      "You found it! It was right behind the fence the whole time... Thank you. Stay a minute? The sun's going down. I always save the sunset for the last stop.",
      NULL, { NULL, NULL }, { NULL, NULL }, { 160, 0 }, NULL,
      "There's a note in the shipping box: \"Thanks for the sunset.\"" } },

  { "Trainee",                          /* the one with the cap, still learning the job */
    0x276, 0x27B, 0, 0, 0x276, 0x278, 0x27A, 0x07DAC0,
    { 0x14, 0x05, 0x06 },              /* Egg, Fullmoon Berry, Cake */
    { 0x02, 0x09, 0x0A, 0x0B, 0x0C },  /* Poison Mushroom, the weeds */
    { { "I'm still learning the shipping job. I'll get it right!",
        "Let's both work hard today, okay?" },
      { "My boss says I'm getting faster. It's because I want to see your farm sooner.",
        "Need a lift home? Ha, I'm kidding. Unless you do." },
      { "I practise my lines before your farm. They never come out right.",
        "You make me want to work twice as hard. Never give up!" },
      { "My goal used to be the truck. Now it's you.",
        "When I'm a real shipper, I'll still stop here first." } },
    { { "Ugh! Weeds? Not cool.", "Oh! Thanks!", "Wow, that's great!", "No way! My favourite! You're the best!" },
      { "Hm... no thanks.", "Thanks a lot!", "This is a good one, I can tell!", "You remembered! Never giving up... on you!" },
      { "From you? Okay... I guess.", "I'll eat it on the truck, thinking of you.", "You always know!", "I'm the luckiest trainee in the world." },
      { "Even this makes me smile. Weird.", "Everything you give me goes in my lucky bag.", "I don't deserve you.", "I love it. I love you. There, I said it!" } },
    { 0x270,
      "Excuse me, rancher! My trainee went to deliver to the mountain this morning and never came back. Could you check on him?",
      0x10, 0x13, 480, 616, 0,
      "Rancher! I got lost... I kept walking in circles. I was scared, but I said to myself, never give up! And then you came. You're my hero.",
      "What do you say?", { "Walk him back", "Tease him" },
      { "Together? ...Yeah. Let's go together.", "Hey! ...Okay, I deserve that. Thanks for coming anyway." },
      { 160, 80 }, NULL,
      "There's a crate by your door with a big drawing of you on it, and the words: \"My hero. Never give up!\"" } },
};

/* The New Year (spring 1), at the top of the mountain where the town waits
 * for the sun: his word for the year, after the game's own (of the five,
 * the game brings Ann's father) */
static const char *const kNewYear[HM_SUITORS] = {
  "Happy New Year! I made a wish when the sun came up. I won't tell you what it was... but you're in it.",
  "Happy New Year. This year I'll build something that lasts. Maybe more than a house.",
  "Happy New Year. Another year of the shop, Ann says. I hope another year of your visits, too.",
  "Happy New Year! New year, same route. Your farm is still my favourite stop.",
  "Happy New Year! My resolution: become a real shipper. And talk to you more. Never give up!",
};
/* At the festivals, before the dance: what each says (the Flower Festival,
 * the Harvest Festival), as the town's people have their festival lines. */
static const char *const kFestival[HM_SUITORS][2] = {
  { "Eve's singing tonight too, but I wanted to see the flowers. And you.",
    "Harvest time! I wrote a little song about pumpkins. Don't laugh." },
  { "We built the stage last night. Don't jump on it too hard.",
    "Good harvest this year? Then the barn I'll build you next will be full." },
  { "My wife loved this festival. Ann's wearing her ribbon today.",
    "Ann made the stew this year. Try it, then tell her it's better than mine." },
  { "No shipping today! Even I get a day off for the flowers.",
    "All the crops of the valley went through my hands this year. Yours were the best." },
  { "My boss said I could come! I've never seen so many flowers.",
    "I carried all the pumpkins up here by myself. Never give up!" },
};

/* The Star Night (winter 24): the day before, where he will be (his first
 * talk of the day, with some love: the girls say theirs that day too);
 * that night, at that place, once the game's own line of his was heard:
 * a friend's word, a sweetheart's (five hearts), a husband's. */
static const struct { const char *tomorrow; const char *tonight[3]; } kStarNight[HM_SUITORS] = {
  { "Tomorrow is the Star Night. Eve doesn't sing, so I'll be at the church, praying with everyone. ...You could come too.",
    { "The stars are out for everyone tonight. I'm glad you came.",
      "I came to wish for a new song. Then you walked in, and I didn't need it anymore.",
      "Every year I'll wish for the same thing: more nights like this one, with you." } },
  { "The Star Night's tomorrow. My brother and I always end up at the bar. Come by, I'll buy you a juice.",
    { "Clear sky, warm bar, good company. Not a bad night, right?",
      "I'd rather be up on the mountain with you, looking at the real stars. Next year?",
      "Let's walk home the long way tonight. Under the stars." } },
  { "Tomorrow night is the Star Night. I'll be at the bar, as every year. A friendly face would be nice.",
    { "My wife loved this night. She said the stars listen. ...Thank you for keeping me company.",
      "I told the stars about you tonight. I think she would approve.",
      "Ann's asleep, the farm is quiet, and you're here. I couldn't ask the stars for more." } },
  { "Star Night tomorrow! I'll be at the church with the trainee. Come and pray with us?",
    { "Did you make a wish? I wished for an easy week. Ha!",
      "I wished you'd come. And here you are. The stars work fast!",
      "Same wish as last year: you. It keeps coming true." } },
  { "Tomorrow's the Star Night! My boss says we go to the church. You'll come, right, Rancher?",
    { "I wished to get stronger! What did you wish for?",
      "I wished... um, it's a secret. But it's about you. Oops!",
      "Tonight I'm not a trainee. I'm just your husband, looking at the stars with you." } },
};

/* The next morning: who comes up the path to say it (as the day before),
 * or 0 when it is something left at the door (said as it is found). */
static const int kNextMorningBy[HM_SUITORS] = { 0, 0, 0x226 /* Ann */, 0, 0 };

/* Married: what he says, by what the house has come to (no child yet; a
 * child on its way, the Harvest Sprites still to come; one child; two),
 * at home and on the farm (the first talk of a day; the second is the
 * wife's help, wife.c). Ann's father speaks of Ann: she is family now. */
enum { NO_CHILD, CHILD_COMING, ONE_CHILD, TWO_CHILDREN };
static const char *const kMarried[HM_SUITORS][4][2] = {
  { { "I wrote another verse today. It's about you, again.",
      "I don't miss the bar at all. The best song is right here." },
    { "I've started a lullaby for the little one the Sprites will bring. Only the first line so far.",
      "Every evening I look down the path. Maybe today the Sprites come knocking." },
    { "The baby fell asleep while I sang. My first fan who doesn't clap... and my favourite.",
      "Go on, I'll watch the little one. We're working on a duet." },
    { "Two little voices in this house now. Eve should hear them: they'd steal her stage.",
      "The children wanted to come to the field. I said only if they sing while you work." } },
  { { "I fixed the squeaky step today. You didn't notice? Good. That's the idea.",
      "This farm is the best thing I ever helped build." },
    { "I built a crib. Then a better one. Then I sanded the first one again, in case the Sprites come early.",
      "My brothers keep asking when the little one comes. I told them: when the crib is perfect." },
    { "The baby grabbed my thumb and wouldn't let go. Strongest grip in the valley. Takes after you.",
      "I'm making a little toolbox for the baby. Small hammer, no nails. Just in case." },
    { "Two cribs in this house, both built by me. Best work I ever did.",
      "The kids are at my brothers'. They'll come back knowing how to saw. A toy saw, don't worry." } },
  { { "Ann brought us a cake. She still doesn't know what to call you. 'The farmer who stole my dad' made her laugh for an hour.",
      "Ann keeps the shop with me now. She says I hum too much to sell anything since the wedding. I'd rather hum here, with you." },
    { "Ann asked if the little one will call her sister or aunt. I said 'Ann' will do.",
      "I raised Ann on my own. This time there are two of us. I'm glad it's you." },
    { "Ann came to hold the baby and cried a little. She says the house sounds like when she was small.",
      "Leave the baby with me. I can rock a crib with one foot and fix a hoe with both hands." },
    { "Ann says we've turned the farm into a nursery. She's here every evening anyway.",
      "Ann wants to teach the children the name of every tool. I told her to start with 'Dad'." } },
  { { "The truck can wait. I'd rather watch you work.",
      "Five o'clock is still my favourite hour. Now I don't have to leave." },
    { "I keep checking the shipping box for the Sprites. Silly, I know. They'll come by the door.",
      "My trainee says he'll be the uncle. I said only if he learns to whistle a lullaby." },
    { "Shipped today: one bottle, one blanket, one very sleepy baby. All delivered with care.",
      "The baby laughs every time the truck honks. A shipper's kid, through and through." },
    { "Two little ones! Double the load, double the fun. I count them like crates at night.",
      "I promised the kids a ride on the truck. Slowly. Very slowly." } },
  { { "I finished my training! Now I'm a shipper... and a husband. Never give up!",
      "I'll carry the heavy things. That's what I'm good at!" },
    { "I'm training to be a dad! Every night I practise holding a sack of flour. Never give up!",
      "When the little one comes, I'll carry the crib, the toys, everything. That's what I'm good at!" },
    { "I changed the baby all by myself! It took three tries. Never give up!",
      "The baby's asleep. I tiptoed all the way out. I'm getting really good at tiptoeing." },
    { "Two kids! My boss says now I'm a real shipper: always carrying something.",
      "I'll take the kids for a walk to the mountain. A short walk! I'll stay on the path!" } },
};
/* his yes to the Blue Feather, and his word over the crib when the Sprites have brought the baby */
static const char *const kYes[HM_SUITORS] = {
  "A Blue Feather... for me? Yes. Yes! I'll marry you! In a week, at the church. I'll write the wedding song myself.",
  "A Blue Feather... for me? Yes! I'll marry you! In a week, at the church. My brothers will build the benches.",
  "A Blue Feather... for me? ...Yes. I'll marry you. In a week, at the church. I have to tell Ann. She'll say she knew it all along.",
  "A Blue Feather... for me? Yes. Yes! I'll marry you! In a week, at the church. Best delivery I ever got.",
  "A Blue Feather... for me? Yes! I'll marry you! In a week, at the church. Never give up... and I didn't!",
};
static const char *const kCrib[HM_SUITORS] = {
  "Your husband leans over the crib. \"...I'll write this little one a song every day.\"",
  "Your husband leans over the crib. \"Hello, little one. I made this crib for you.\"",
  "Your husband leans over the crib. \"Hello, little one. Wait until your big sister Ann meets you.\"",
  "Your husband leans over the crib. \"Welcome home, little one. Handle with care.\"",
  "Your husband leans over the crib. \"Hi! I'm your dad! ...Wow. I'm a dad.\"",
};
/* ...and when it is the second: the first one is there too */
static const char *const kCrib2[HM_SUITORS] = {
  "Your husband leans over the crib, the older one on his knee. \"Listen... your little brother or sister. Now we're a trio.\"",
  "Your husband leans over the crib, the older one holding his hand. \"See? I built it big enough for two.\"",
  "Your husband leans over the crib. \"Hello, little one. Two big ones are waiting for you: Ann, and this one here. Ann will cry again, you'll see.\"",
  "Your husband leans over the crib, the older one peeking. \"Second delivery of the season. Handle with even more care.\"",
  "Your husband leans over the crib, the older one on his shoulders. \"Two! I'm a dad twice! Never give up... on naps.\"",
};

/* Ann, once the player has married her father: what she says to the player
 * (the first talk of a day; then her own lines, the game's), by what the
 * house has come to, two a state, one a day. */
static const char *const kAnn[4][2] = {
  { "Hi! ...It's still strange. You married my dad! He hums all day now. I'm happy for you two, really.",
    "Dad says the farm is the best place he's ever lived. Don't tell him I said it, but I think he means you." },
  { "Dad told me! The Harvest Sprites are bringing a baby. I'm going to be a big sister. At my age!",
    "I'm knitting a little hat for the baby. It's a bit big... the baby will grow into it." },
  { "How's my little brother or sister? Dad sings to the baby every night. Badly. Don't tell him.",
    "Can I come over tonight and hold the baby? I just can't stay away." },
  { "Two little ones! When I come over they both pull my ponytail. I love being a big sister.",
    "Dad says the house is too noisy now. Then he smiles. He's never been this happy." },
};
/* the same on the town's own days (the festivals, the Star Night), after her own line */
static const char *const kAnnFest[4][2] = {
  { "My first festival with Dad married! He keeps looking for you in the crowd. Go on, he's waiting.",
    "Dad dressed up today. He says it's for the festival. I think it's for you." },
  { "Next year there'll be one more of us at the festival. Dad already bought a tiny hat for it.",
    "Dad says the Harvest Sprites are busy today too. I hope they bring the baby soon!" },
  { "Next year the baby comes with us. I'll carry the little one around all day, you'll see.",
    "Who's watching the baby today? ...The Harvest Sprites? Then it's in good hands." },
  { "Next year I'll bring my little brothers and sisters. Dad says that's what festivals are for.",
    "A whole family at the festival... Mom would have loved to see Dad this happy." },
};
/* ...on the autumn 20 festival, the egg hunt (her father is not there: the
 * game brings him to the others, not to this one) */
static const char *const kAnnEggs[4] = {
  "Dad stayed home. He says egg hunts are for young people. I'll find one for him... and one for you!",
  "Next year the little one can hunt eggs with us! I'll show them all the good hiding places.",
  "I'm saving the prettiest egg for the baby. Dad says it's too small to hold one. I'll keep it until it isn't.",
  "Two little ones at home means two eggs to find! Dad stayed with them. Come on, help me look!",
};
/* ...and on Thanksgiving (winter 10), when she bakes a cake as the girls do */
static const char *const kAnnThanks[4] = {
  "I baked a cake for Thanksgiving. Dad says it's the first one he's eaten without being scared. To my new family!",
  "Next Thanksgiving I'll bake a tiny cake too, for the little one the Sprites will bring.",
  "I baked a little cake for the baby. Dad says babies can't eat cake. Then I'll eat it for them.",
  "Three cakes this year: one for you two, and one for each little one. Being a big sister is a lot of baking.",
};
enum { ANN_FROM = 0x226, ANN_TO = 0x22D };            /* her pictures (the festivals' slot of hers) */
/* Married to her father, Ann keeps the family's store (map $22, the door
 * at (408, 856) in town) most of the day: there she stands at the counter,
 * in her father's slot and script (the store's "Welcome." and its sale are
 * the game's), and her father is not there; nor is she anywhere else in its
 * hours (Monday to Friday, 9:00 to 17:00, not the town's days: the store's
 * door is the game's, shut on Saturdays, Sundays and from 17:00). */
enum { STORE_MAP = 0x22, STORE_FROM = 9, STORE_TO = 17, DAD_FROM = 0x296, DAD_TO = 0x29C };
static uint32_t s_counter_slot;                      /* the slot at the counter, dressed as her */
/* ── What they say ──────────────────────────────────────────────────────
 * Wrapped to the box's width, a page each say(); the box opens at the end
 * of the frame. A question may follow the pages: two answers on the
 * box's last line, as the game's own choices. In English, or in Japanese
 * with the Japanese ROM (textbox_words). */
enum { PAGES = 6 };   /* as many as the box takes (textbox.h) */
static char s_said[PAGES * TEXTBOX_LINES][TEXTBOX_BYTES];   /* the pages' lines */
static int s_said_pages;
static bool s_want_dialog;
static TextboxTalk s_talk;
static struct {
  bool asked, open;                    /* a question follows the pages / it is on screen */
  char line[2][TEXTBOX_BYTES];
  const char *opt[2];
  int sel;
  TextboxPrinter printer;
  void (*answered)(int choice);
} Q;

static void say(const char *words)
{
  int n = textbox_wrap(textbox_words(words), s_said + s_said_pages * TEXTBOX_LINES, (PAGES - s_said_pages) * TEXTBOX_LINES);
  s_said_pages += (n + TEXTBOX_LINES - 1) / TEXTBOX_LINES;
  s_want_dialog = true;
}
/* a question after what is said: two lines at most, two answers */
static void ask(const char *question, const char *a, const char *b, void (*answered)(int))
{
  memset(&Q, 0, sizeof Q);
  textbox_wrap(textbox_words(question), Q.line, 2);
  Q.opt[0] = textbox_words(a); Q.opt[1] = textbox_words(b);
  Q.answered = answered;
  Q.asked = true;
  s_want_dialog = true;
}

/* ── Small helpers ──────────────────────────────────────────────────── */
static int today(void) { return g_ram[HM_YEAR] * 120 + (g_ram[HM_SEASON] & 3) * 30 + g_ram[HM_DAY]; }
static int love(int who) { return g_hm_suitor[who] & LOVE; }
static void add_love(int who, int d)
{
  d = d >= 0 ? (d + 3) / 4 * 4 : -((-d + 3) / 4 * 4);   /* steps of 4 (src/save.c) */
  int v = love(who) + d;
  if (v < 0) v = 0;
  if (v > MOST_LOVE) v = MOST_LOVE;
  g_hm_suitor[who] = (uint16_t)((g_hm_suitor[who] & ~LOVE) | v);
}
static int tier(int who)               /* 0-3: up to 299, 599, 899, more */
{
  int l = love(who);
  return l < 300 ? 0 : l < 600 ? 1 : l < 900 ? 2 : 3;
}
static int slot16(uint32_t at, int field) { return g_ram[at + field] | g_ram[at + field + 1] << 8; }
static void set16(uint32_t at, int field, int v) { g_ram[at + field] = (uint8_t)v; g_ram[at + field + 1] = (uint8_t)(v >> 8); }
/* a slot's script, by its address in the USA ROM (as it is named here:
 * another version has it where src/romver.c says), and one put in a slot */
static uint32_t script_of(uint32_t at) { return hm_rom_usa((uint32_t)g_ram[at + SLOT_SCRIPT_BANK] << 16 | (uint32_t)slot16(at, SLOT_SCRIPT)); }
static void set_script(uint32_t at, uint32_t usa)
{
  uint32_t a = hm_rom_at(usa);
  set16(at, SLOT_SCRIPT, (int)(a & 0xFFFF));
  g_ram[at + SLOT_SCRIPT_BANK] = (uint8_t)(a >> 16);
}
static bool bad_weather(void) { return hm_rd16(g_ram, HM_WEATHER_FLAGS) & (0x0002 | 0x0008); }   /* rain, snow */
static bool special_day(void) { return hm_rd16(g_ram, HM_WEATHER_FLAGS) & 0x0100; }               /* a festival */
static bool date_is(int season, int day) { return g_ram[HM_SEASON] == season && g_ram[HM_DAY] == day; }
enum { SPRING, SUMMER, AUTUMN, WINTER };
static bool star_night_eve(void) { return date_is(WINTER, 23); }
/* The town's own days, when its people gather (src/mapevents.c: the town,
 * the player's house): the New Year, the Flower Festival, the Harvest
 * Festival, the autumn 20 festival, Thanksgiving (winter 10), the Star
 * Night. Their people then have that day's scripts. */
static bool town_day(void)
{
  return date_is(SPRING, 1) || date_is(SPRING, 23) || date_is(AUTUMN, 12) || date_is(AUTUMN, 20) ||
         date_is(WINTER, 10) || date_is(WINTER, 24);
}
static bool on_farm(void) { return g_ram[HM_MAP_ID] <= 3; }
static bool in_house(void) { int m = g_ram[HM_MAP_ID]; return m >= 0x15 && m <= 0x17; }
static int husband(void)               /* the suitor married (0-4), or -1 */
{
  return (g_hm_suitor_wed & WED_MARRIED) && (g_hm_suitor_wed & WED_WHO) ? (g_hm_suitor_wed & WED_WHO) - 1 : -1;
}
static bool a_wife(void) { return hm_rd16(g_ram, HM_FLAGS_66) & 0x001F; }   /* married to a girl */
static bool goddess_taken(void) { return g_hm_goddess_on && (g_hm_goddess_flags & 0x06); }   /* engaged or married */

/* the player is in control, no box open, not busy (as the pause menu's) */
static bool player_free(bool holding_is_fine)
{
  uint16_t act = hm_rd16(g_ram, HM_PLAYER_ACTION), state = hm_rd16(g_ram, HM_GAME_STATE);
  return hm_diary_loaded(g_ram) && g_ram[HM_INPUT_STATE] == 1 &&
         (act == 0 || act == 1 || act == 2 || act == 9) &&
         (holding_is_fine || g_ram[HM_ITEM_ON_HAND] == 0) &&
         !(state & (0x0010 | 0x0800)) &&                              /* the dog, carried */
         !(hm_rd16(g_ram, HM_FLAGS_60) & 0x0006) &&                   /* the hot spring */
         (hm_rd16(g_ram, HM_FLAGS_5A) & 0xC000) == 0x8000;            /* faded in, no box open */
}
static void player_ahead(int *x, int *y)
{
  static const int ahead[4][2] = { { 0, 16 }, { 0, -16 }, { 16, 0 }, { -16, 0 } };
  int f = hm_rd16(g_ram, HM_PLAYER_DIRECTION) & 3;
  *x = hm_rd16(g_ram, HM_PLAYER_X) + ahead[f][0];
  *y = hm_rd16(g_ram, HM_PLAYER_Y) + ahead[f][1];
}

/* Free ground, as the game's own collision sees it (collision.c, and the
 * wife's help in wife.c): the tile under a point is free when its property
 * blocks no part of it; the doors' tiles ($C0-$CF) are left alone. A person
 * stands on his feet: the point (x, y) and 6 pixels to each side must be
 * free, and nobody else may be standing within 14 pixels. */
static int map_w(void) { uint8_t c = g_ram[HM_MAP_WIDTH]; return c == 1 ? 16 : c == 2 ? 32 : 64; }
static uint32_t tile_props(void) { return (uint32_t)(g_ram[HM_TILE_PROPS] | g_ram[HM_TILE_PROPS + 1] << 8 | g_ram[HM_TILE_PROPS_BANK] << 16); }
static bool free_point(int x, int y)
{
  int tx = x >> 4, ty = y >> 4, w = map_w();
  if (x < 16 || y < 16 || tx >= w - 1 || ty >= 63) return false;
  uint8_t t = g_ram[HM_MAP_TILES + ty * w + tx];
  if (t >= 0xC0 && t <= 0xCF) return false;
  return !(hm_bus_rd8(g_ram, tile_props() + 4u * t + 2) & 0x1F);
}
static bool someone_at(int x, int y, int except)
{
  for (int n = 0; n < SLOT_COUNT; n++) {
    uint32_t at = SLOT_AT(n);
    if (n == except || !g_ram[at] || (g_ram[at + SLOT_FLAGS] & 0x40)) continue;
    if (abs(slot16(at, SLOT_X) - x) < 14 && abs(slot16(at, SLOT_Y) - y) < 14) return true;
  }
  return abs(hm_rd16(g_ram, HM_PLAYER_X) - x) < 14 && abs(hm_rd16(g_ram, HM_PLAYER_Y) - y) < 14;
}
static bool free_ground(int x, int y) { return free_point(x - 6, y) && free_point(x + 6, y) && free_point(x, y - 4); }
/* the free place nearest to (x, y), looked for in rings 8 pixels apart, up
 * to 64 pixels away; (x, y) itself when nothing is free */
static void nearest_free(int *x, int *y, int except)
{
  for (int r = 0; r <= 64; r += 8)
    for (int dy = -r; dy <= r; dy += 8)
      for (int dx = -r; dx <= r; dx += 8) {
        if (abs(dx) != r && abs(dy) != r) continue;         /* the ring only */
        int nx = *x + dx, ny = *y + dy;
        if (free_ground(nx, ny) && !someone_at(nx, ny, except)) { *x = nx; *y = ny; return; }
      }
}

/* the slot as a still picture of ours, made by the game on its next frame
 * (as goddess.c's put): an idle script of the game's own, $B3:8DED */
enum { IDLE_SCRIPT = 0xB38DED };
static bool ours(uint32_t at)
{
  uint32_t pc = script_of(at);
  return g_ram[at] && pc >= IDLE_SCRIPT && pc < IDLE_SCRIPT + 6;
}
static void put(int number, int sprite, bool flip, int x, int y)
{
  uint32_t at = SLOT_AT(number);
  nearest_free(&x, &y, number);                      /* never on a fence, a stump or someone */
  memset(&g_ram[at], 0, 0x40);
  g_ram[at + SLOT_IN_USE] = 1;
  g_ram[at + SLOT_FLAGS] = 0x03;                    /* a picture; make its game object */
  g_ram[at + SLOT_FRAMES] = 1;
  set16(at, SLOT_SPRITE, sprite); set16(at, SLOT_LAST_SPRITE, sprite);
  g_ram[at + SLOT_ANIMATION] = flip ? 0x40 : 0;
  set16(at, SLOT_X, x); set16(at, SLOT_Y, y);
  memcpy(&g_ram[at + SLOT_HOME_X], &g_ram[at + SLOT_X], 4);
  set_script(at, IDLE_SCRIPT);
  g_ram[at + SLOT_NUMBER] = (uint8_t)number;
}
/* gone: the game drops its object (flag $40), and the slot is freed once
 * it has: UpdateSlotSprite writes the last sprite (+18) when it runs the
 * slot, marked $FFFF meanwhile. Freed before (a frame the game runs no
 * slots: a text box, a menu), its object would stay on the map. The
 * Goddess's slots (goddess.c) run the same idle script and are taken away
 * the same way: this keeps from freeing hers too soon as well. */
enum { DROPPING = 0xFFFF };
static void take_away(int number)
{
  uint32_t at = SLOT_AT(number);
  if (!ours(at)) return;
  /* never made (its object still to be made): only freed; dropping its
   * object would drop object 0, someone else's */
  if (g_ram[at + SLOT_FLAGS] & 0x02) { g_ram[at + SLOT_IN_USE] = 0; return; }
  if (g_ram[at + SLOT_FLAGS] & 0x40) { if (slot16(at, SLOT_LAST_SPRITE) != DROPPING) g_ram[at + SLOT_IN_USE] = 0; return; }
  g_ram[at + SLOT_FLAGS] |= 0x40;
  set16(at, SLOT_LAST_SPRITE, DROPPING);
}
/* a new picture for a slot of ours (or the flip) */
static void show(int number, int sprite, bool flip)
{
  uint32_t at = SLOT_AT(number);
  if (slot16(at, SLOT_SPRITE) == sprite && !!(g_ram[at + SLOT_ANIMATION] & 0x40) == flip) return;
  set16(at, SLOT_SPRITE, sprite);
  g_ram[at + SLOT_ANIMATION] = (uint8_t)((g_ram[at + SLOT_ANIMATION] & ~0x40) | (flip ? 0x40 : 0));
  if (g_ram[at + SLOT_FLAGS] & 0x02) {              /* not on screen yet: it is made with this picture */
    set16(at, SLOT_LAST_SPRITE, sprite);
    return;
  }
  g_ram[at + SLOT_FLAGS] |= 0x04;                   /* the picture changed */
}

/* Our slots: the game's own people use the first ones on each map; the
 * wife's is $13 (goddess.c), the children's $14 and $15. */
/* the dog takes $16; the Goddess (goddess.c) her imp $17 and her sparkles $18;
 * the festival guests $1B-$1F are only on the festival maps */
enum { HUSBAND_SLOT = 0x13, VISITOR_SLOT = 0x1C, HELPER_SLOT = 0x1D, BABY_SLOT = 0x1E, GUEST_SLOT = 0x1B };

/* ── 2. Talking and gifts ─────────────────────────────────────────────── */
static bool listed(const uint8_t *list, int n, uint8_t item)
{
  for (int i = 0; i < n && list[i]; i++) if (list[i] == item) return true;
  return false;
}
static unsigned sale_money(uint8_t item)
{
  uint32_t a = HM_ROM(SALE_TABLE) + 3u * item + 2u;
  return g_rom[(a >> 16 & 0x3F) << 15 | (a & 0x7FFF)];
}
/* what the bag takes (native/mods.c, bag_item): the things one would give */
static bool giftable(uint8_t it)
{
  return (it >= 0x01 && it <= 0x0C) || (it >= 0x10 && it <= 0x19) || it == 0x24 || (it >= 0x58 && it <= 0x5A);
}
/* the thing in the hands goes, the game's own way (as the bag) */
static bool take_from_hands(uint8_t it)
{
  for (int i = 0; i < 10; i++) {
    uint8_t *o = &g_ram[HM_MAP_OBJECTS + 16 * i];
    if ((o[0] & 1) && o[3] == it && o[2] == CARRIED) { o[2] = SHIPPED; return true; }
  }
  return false;
}

static int children(void);
static void talk(int who)
{
  const Suitor *s = &kSuitors[who];
  if (who == husband()) { say(kMarried[who][children()][on_farm() ? 1 : 0]); wife_talked_to(); return; }
  if (star_night_eve() && !(g_hm_suitor[who] & TALKED) && love(who) >= STAR_HINT_LOVE) say(kStarNight[who].tomorrow);
  else say(s->talk[tier(who)][(g_hm_suitor[who] & TALKED) ? 1 : 0]);   /* the second line once talked to today */
  if (!(g_hm_suitor[who] & TALKED)) { g_hm_suitor[who] |= TALKED; add_love(who, TALK_LOVE); }
}

static void give(int who, uint8_t it)
{
  const Suitor *s = &kSuitors[who];
  if (!giftable(it)) { say("I can't take that, sorry."); return; }
  if (g_hm_suitor[who] & GIFTED) { say("Another one? Thanks, but once a day is plenty."); return; }   /* it stays in the hands */
  if (!take_from_hands(it)) return;                  /* not found in the hands: leave it */
  int t = tier(who), like, d;
  if (listed(s->favourites, COUNT(s->favourites), it)) { like = FAVOURITE; d = FAVOURITE_LOVE; }
  else if (listed(s->disliked, COUNT(s->disliked), it)) { like = DISLIKED; d = DISLIKED_LOVE; }
  else {
    unsigned m = sale_money(it);
    like = m >= 30 ? FINE : PLAIN;
    d = m ? (int)m : PLAIN_LOVE;
  }
  g_hm_suitor[who] |= GIFTED;
  add_love(who, d);
  say(s->gift[t][like]);
}

/* the slot is suitor `who`'s, by its picture (and, for the carpenter, its
 * script: his, not his brother's: on the mountain by the house at (664,
 * 504), the first visit's ($B3:EE81) and every weekday's after it
 * ($B3:AB9B, the same place); on the Star Night, the first of the two at
 * the bar, $B4:84B2) */
enum { STAR_CARPENTER_FROM = 0xB484B2, STAR_CARPENTER_TO = 0xB484C9, DAY_CARPENTER_FROM = 0xB3AB9B, DAY_CARPENTER_TO = 0xB3ABDA };
static bool is_him(uint32_t at, int who)
{
  const Suitor *s = &kSuitors[who];
  int sprite = slot16(at, SLOT_SPRITE);
  if (!g_ram[at + SLOT_IN_USE] || sprite < s->sprite_from || sprite > s->sprite_to) return false;
  if (!s->script_from || ours(at)) return true;
  uint32_t pc = script_of(at);
  if (pc >= STAR_CARPENTER_FROM && pc < STAR_CARPENTER_TO) return true;
  if (pc >= DAY_CARPENTER_FROM && pc < DAY_CARPENTER_TO) return true;
  return pc >= (0xB30000u | (uint32_t)s->script_from) && pc < (0xB30000u | (uint32_t)s->script_to);
}
static int who_in_slot(uint32_t at)
{
  for (int who = 0; who < HM_SUITORS; who++) if (is_him(at, who)) return who;
  return -1;
}
static bool festival_map(void);
/* the suitor in front of the player (and his slot), or -1; handing
 * something over (a thing in the hands, the Blue Feather), across a counter
 * too: the tile ahead blocked, him on the other side (Ann's dad behind his) */
static int suitor_at(int fx, int fy, int *slot);
static int suitor_in_front(int *slot, bool across)
{
  int fx, fy;
  player_ahead(&fx, &fy);
  int who = suitor_at(fx, fy, slot);
  if (who >= 0 || !across || free_point(fx, fy)) return who;
  return suitor_at(2 * fx - hm_rd16(g_ram, HM_PLAYER_X), 2 * fy - hm_rd16(g_ram, HM_PLAYER_Y), slot);
}
static int suitor_at(int fx, int fy, int *slot)
{
  for (int n = 0; n < SLOT_COUNT; n++) {
    if (!festival_map() && (n == VISITOR_SLOT || n == HELPER_SLOT || n == BABY_SLOT)) continue;   /* the ones who come, not him
                                                     * (at the festivals these slots are the men brought there) */
    uint32_t at = SLOT_AT(n);
    int who = who_in_slot(at);
    if (who < 0) continue;
    int dx = slot16(at, SLOT_X) - fx, dy = slot16(at, SLOT_Y) - fy;
    if (dx >= -12 && dx <= 12 && dy >= -12 && dy <= 12) { if (slot) *slot = n; return who; }
  }
  return -1;
}

/* ── 3. The heart event ─────────────────────────────────────────────────
 * As the girls' are in the game: once his love reaches five hearts, on a
 * morning of good weather that is not a festival, someone comes to the
 * farm (in front of the house's door) and asks for help. He is then
 * somewhere else (the mountain, the town) until the player finds him;
 * talking to him there is his scene (as the girls': their scenes wait for
 * the player to talk), with a choice, and then the day is over (the
 * night comes, as when the player goes to bed). The next morning there is
 * something on the farm. Once each: g_hm_suitor_events. */
enum { CALL_FROM = 6, CALL_TO = 12 };          /* the morning: the hours someone may come */
static struct {
  enum { EV_NONE, EV_ARRIVING, EV_CALLED, EV_FOUND, EV_OVER } state;
  int who;
  int day;                                     /* the day it happened (the next one says what came of it) */
  int next_day_said;                           /* that day's line was said */
  bool end_day;                                /* the day ends once the box is closed */
} E = { EV_NONE, -1, -1, -1, false };

/* the game's visitor days (mapevents.c, visitor_day): 2-7, 13-17, 25-28 */
static bool visitor_day(void)
{
  int d = g_ram[HM_DAY];
  return (d >= 2 && d <= 7) || (d >= 13 && d <= 17) || (d >= 25 && d <= 28);
}
static int event_due(void)
{
  if (husband() >= 0 || (g_hm_suitor_wed & WED_ENGAGED)) return -1;
  for (int who = 0; who < HM_SUITORS; who++)
    if (love(who) >= EVENT_LOVE && !(g_hm_suitor_events & (1u << who))) return who;
  return -1;
}
static void event_answer(int choice)
{
  const HeartEvent *e = &kSuitors[E.who].event;
  add_love(E.who, e->love[choice]);
  say(e->answer[choice]);
  E.end_day = true;
}
enum { SETTLE_FRAMES = 60 };                   /* a map just entered: let it be seen a moment first */
/* The player held still while someone walks up, as the game's own scenes
 * hold him (Event_DisablePlayerControl: game state bit $4000 off, the
 * script's buttons and wait cleared); everybody else keeps moving. Given
 * back only if it was ours to give. (Not the input state 2: that is "a
 * text box is waiting", and it stops every person on the map.) */
static bool s_holding;
static void hold_player(void)
{
  if (!s_holding && !(hm_rd16(g_ram, HM_GAME_STATE) & 0x4000)) return;   /* a scene of the game's holds him */
  s_holding = true;
  hm_wr16(g_ram, HM_GAME_STATE, (uint16_t)(hm_rd16(g_ram, HM_GAME_STATE) & ~0x4000));
  hm_wr16(g_ram, HM_SCRIPT_BUTTONS, 0);
  hm_wr16(g_ram, HM_WAIT_FRAMES, 0);
}
static void release_player(void)
{
  if (!s_holding) return;
  s_holding = false;
  hm_wr16(g_ram, HM_GAME_STATE, (uint16_t)(hm_rd16(g_ram, HM_GAME_STATE) | 0x4000));
}
/* As the game's own visits (the farm's map events, src/mapevents.c: at
 * 6:00:00 on a visitor day; watched in a test with Maria's): the time
 * stands still indoors, so the first step out of the house in the morning
 * is at 6:00:00; the player is held at the door (hold_player) and
 * whoever comes walks up the
 * stone path from below the screen, about a pixel a frame, stops 16
 * pixels in front, and talks; then walks back the way they came. Walking: two frames each way, the back
 * ones (front + 2) going up, the front ones going down. */
enum { MESSENGER_STOP = 16, MESSENGER_STEP = 8, MESSENGER_WAIT = 180, OFF_SCREEN = 40 };
/* a little below what the screen shows: where the messenger comes from and goes back to */
static int below_the_screen(void) { return hm_rd16(g_ram, HM_CAMERA_Y) + mods_screen_bottom() + OFF_SCREEN; }
static struct { int x, y, to_y, frames, sprite; const char *words; bool going, gone, next_morning; } M;
static void messenger_show(bool up)
{
  int front = M.sprite;
  show(VISITOR_SLOT, front + (up ? 2 : 0) + (M.frames / MESSENGER_STEP) % 2, false);
  set16(SLOT_AT(VISITOR_SLOT), SLOT_X, M.x);
  set16(SLOT_AT(VISITOR_SLOT), SLOT_Y, M.y);
}
static bool player_held(void) { return E.state == EV_ARRIVING || (E.state == EV_CALLED && !M.gone && on_farm()); }   /* coming, and going */
static void event_tick(void)
{
  static int map_was = -1, came_from = -1, settled;
  int map = g_ram[HM_MAP_ID];
  if (map != map_was) { came_from = map_was; map_was = map; settled = 0; }
  /* out of the house, onto the farm, on a morning someone is coming: hold the player at once */
  if (E.state == EV_NONE && on_farm() && came_from >= 0x15 && came_from <= 0x17 && settled == 0 &&
      !bad_weather() && !special_day() && E.day != today() && visitor_day() &&
      g_ram[HM_HOUR] == 6 && g_ram[HM_MINUTES] == 0) {
    if (E.who >= 0 && today() == E.day + 1 && kNextMorningBy[E.who] && E.next_day_said != today()) {
      E.next_day_said = today();                     /* the next morning: someone comes to say what came of it */
      memset(&M, 0, sizeof M);
      M.sprite = kNextMorningBy[E.who]; M.words = kSuitors[E.who].event.next_day; M.next_morning = true;
      E.state = EV_ARRIVING; hold_player();
    } else {
      int who = event_due();
      if (who >= 0) {
        E.who = who; E.state = EV_ARRIVING; E.day = today(); E.end_day = false;
        memset(&M, 0, sizeof M);
        M.sprite = kSuitors[who].event.messenger; M.words = kSuitors[who].event.call;
        hold_player();
      }
    }
  }
  if (settled < SETTLE_FRAMES && E.state != EV_ARRIVING) { settled++; return; }
  if (settled < SETTLE_FRAMES) settled++;
  /* the next morning: what came of it, found at the door (unless someone comes to say it) */
  if (E.day >= 0 && E.who >= 0 && !kNextMorningBy[E.who] && today() == E.day + 1 && E.next_day_said != today() &&
      on_farm() && player_free(false)) {
    E.next_day_said = today();
    say(kSuitors[E.who >= 0 ? E.who : 0].event.next_day);
  }
  switch (E.state) {
  case EV_NONE:
    return;
  case EV_ARRIVING:                                  /* they come walking up the path */
    if (!on_farm()) { release_player(); E.state = EV_NONE; if (!M.next_morning) E.day = -1; return; }
    /* (the player keeps facing the way he came out: down the path) */
    if (!M.going) {
      hold_player();                                 /* the player waits at the door */
      if (settled < SETTLE_FRAMES || !(hm_rd16(g_ram, HM_FLAGS_5A) & 0x8000)) return;   /* until the farm is all in */
      for (int n = 1; n < HUSBAND_SLOT; n++)         /* a visit of the game's own this morning (its people: */
        if (g_ram[SLOT_AT(n)] && !ours(SLOT_AT(n))) {   /* the first slots): ours another day */
          release_player(); E.state = EV_NONE; if (!M.next_morning) E.day = -1; return;
        }
      if (g_ram[SLOT_AT(VISITOR_SLOT)]) {            /* taken: never keep the player waiting for long */
        if (++M.frames > MESSENGER_WAIT) { release_player(); E.state = EV_NONE; if (!M.next_morning) E.day = -1; }
        return;
      }
      M.x = hm_rd16(g_ram, HM_PLAYER_X);
      M.y = below_the_screen();
      M.to_y = hm_rd16(g_ram, HM_PLAYER_Y) + MESSENGER_STOP;
      M.going = true;
      put(VISITOR_SLOT, M.sprite + 2, false, M.x, M.y);
      messenger_show(true);                          /* out of sight, below the screen, on the path */
      return;
    }
    M.to_y = hm_rd16(g_ram, HM_PLAYER_Y) + MESSENGER_STOP;
    hold_player();
    if (M.y > M.to_y) { M.y--; M.frames++; messenger_show(true); return; }
    show(VISITOR_SLOT, M.sprite, false);            /* there: facing the player */
    say(M.words);
    E.state = EV_CALLED;                           /* the player still waits: until they are gone */
    M.frames = 0;
    return;
  case EV_CALLED: {                                  /* off they go; he is where he is */
    const HeartEvent *e = &kSuitors[E.who].event;
    if (on_farm() && !M.gone && ours(SLOT_AT(VISITOR_SLOT))) {   /* heard: back down the path, off the farm */
      hold_player();                               /* the player waits, as in the game's scenes */
      if (s_said_pages) return;
      if (M.y < below_the_screen()) { M.y++; M.frames++; messenger_show(false); return; }
      take_away(VISITOR_SLOT);                     /* out of sight: gone */
      M.gone = true;
      release_player();
      if (M.next_morning) E.state = EV_NONE;       /* said: nothing more to it */
      return;
    }
    if (!M.gone) { M.gone = true; release_player(); }   /* (the farm left another way: the player is free) */
    if (M.next_morning) { if (!on_farm()) E.state = EV_NONE; return; }
    if (today() != E.day) { E.state = EV_NONE; return; }   /* never found: another day */
    if (map < e->map_from || map > e->map_to) return;
    const Suitor *s = &kSuitors[E.who];
    int sprite = e->pose == 1 ? s->back : e->pose == 2 ? s->side : s->front;
    if (!ours(SLOT_AT(VISITOR_SLOT))) { if (g_ram[SLOT_AT(VISITOR_SLOT)]) return; put(VISITOR_SLOT, sprite, false, e->x, e->y); }
    return;                                        /* until the player talks to him (event_talk) */
  }
  case EV_FOUND:
    if (!s_said_pages && !Q.asked && !Q.open && E.end_day) {   /* all said: the night comes */
      E.end_day = false;
      take_away(VISITOR_SLOT);
      g_ram[HM_TIME_RUNNING] |= 0x02;                          /* as going to bed does (UpdateTime) */
      E.state = EV_OVER;
    }
    return;
  case EV_OVER:
    take_away(VISITOR_SLOT);
    if (today() != E.day) E.state = EV_NONE;
    return;
  }
}
/* (from the player's A) he is found, in front of the player: his scene. As
 * the girls' in the game (Ann's, Nina's, Ellen's, Eve's: their scripts wait
 * for the player to talk to them), walking up to him is not enough. True:
 * said. */
static void face_player(int who, int slot);
static bool event_talk(void)
{
  if (E.state != EV_CALLED || E.who < 0 || M.next_morning || !M.gone || today() != E.day) return false;
  const HeartEvent *e = &kSuitors[E.who].event;
  int map = g_ram[HM_MAP_ID];
  uint32_t at = SLOT_AT(VISITOR_SLOT);
  if (map < e->map_from || map > e->map_to || !ours(at)) return false;
  int fx, fy;
  player_ahead(&fx, &fy);
  int dx = slot16(at, SLOT_X) - fx, dy = slot16(at, SLOT_Y) - fy;
  if (dx < -12 || dx > 12 || dy < -12 || dy > 12) return false;
  face_player(E.who, VISITOR_SLOT);                  /* he turns to the player */
  bool flower = e->flower && g_ram[HM_ITEM_ON_HAND] == IT_FLOWER && (hm_rd16(g_ram, HM_GAME_STATE) & 0x0002);
  say(e->scene);
  if (flower && take_from_hands(IT_FLOWER)) {
    say(e->flower);
    add_love(E.who, e->love[0] + 100);
    E.end_day = true;
  } else if (e->question) ask(e->question, e->opt[0], e->opt[1], event_answer);
  else { add_love(E.who, e->love[0]); E.end_day = true; }
  g_hm_suitor_events |= (uint8_t)(1u << E.who);
  E.state = EV_FOUND;
  return true;
}

/* ── 4. The festivals: a dance ──────────────────────────────────────────
 * As the game's own (watched in tests at the Flower Festival): everybody
 * gathers in the square (map $08; the town sends the player there); the
 * mayor asks whether to start the dance and, with a yes, says "pick your
 * partner" (texts $234 / $235): from then on ($7F1F74 bit $0800) talking
 * to a girl turns her to the player and starts the dance: the square again
 * (map $08 reloaded), the couples dancing, and the partner in slot 7 at
 * the player's side, facing him ($7F1F7B = 2 during it).
 *
 * The Harvest Festival (map $09, autumn 12) has the same dance after its
 * stew, with two differences (its scripts in bank $B4): the mayor's "pick
 * your partner" is bit 5 of $7F1F74 (bit 11 is set there all day), and a
 * girl chosen (the second time she is talked to) does not change the map:
 * she sets the scene flag 2 ($7F1F7A), which the festival's own script
 * waits for, and the couples dance where they stand, her in slot 7.
 *
 * Before that, each of the men has his festival line (kFestival). The men
 * the game does not bring are put among the people. After "pick your
 * partner", A in front of one of them is the same choice: he turns, says a
 * word, and the same dance starts (as the girls' scripts start it); in it,
 * the partner in slot 7 is him: the game's steps with his pictures, as at
 * the wedding (dressed). What the dance gives the girls' hearts is given
 * back; he gets his. */
enum { FLOWER_FESTIVAL = 0x08, HARVEST_FESTIVAL = 0x09, DANCING = 2, PARTNER_SLOT = 7,
       FLOWER_PARTNER_TIME = 0x0800, HARVEST_PARTNER_TIME = 0x0020, HARVEST_PARTNER_CHOSEN = 0x0004 /* scene flag 2 */ };
/* where the men the game does not bring stand: away from the mayor and his
 * wife (left, (88, 232) and (120, 248)) and the ways to them: the open
 * right side and the front of the square, 64 pixels apart */
static const int kGuestSpots[2][HM_SUITORS][2] = {
  /* the Flower Festival: Eve's fan not at (200, 376), in the flowers along the wall (hidden, out of reach) */
  { { 232, 328 }, { 376, 280 }, { 328, 376 }, { 376, 328 }, { 264, 376 } },
  /* the Harvest Festival */
  { { 200, 376 }, { 376, 280 }, { 328, 376 }, { 376, 328 }, { 264, 376 } },
};
static int s_danced_day = -1;
static struct { int who; bool asked, on; uint16_t girls[5]; int left_out; } P = { -1 };   /* on: from the change of map to the end */
static bool festival_map(void) { int m = g_ram[HM_MAP_ID]; return m == FLOWER_FESTIVAL || m == HARVEST_FESTIVAL; }
static bool partner_time(void)
{
  uint16_t mark = g_ram[HM_MAP_ID] == HARVEST_FESTIVAL ? HARVEST_PARTNER_TIME : FLOWER_PARTNER_TIME;
  return festival_map() && (hm_rd16(g_ram, HM_FLAGS_74) & mark) && g_ram[0x11F7B] != DANCING;
}
static bool dancing(void) { return festival_map() && g_ram[0x11F7B] == DANCING; }
static bool present(int who)
{
  for (int n = 0; n < SLOT_COUNT; n++) if (is_him(SLOT_AT(n), who)) return true;
  return false;
}
static void festival_tick(void)
{
  static int map_was = -1;
  int map = g_ram[HM_MAP_ID];
  bool fest = festival_map() && hm_diary_loaded(g_ram) && !dancing() && !P.on;
  if (P.who >= 0 && !festival_map()) {             /* the festival is over: the girls' hearts as they were */
    for (int i = 0; i < 5; i++) hm_wr16(g_ram, HM_HEARTS_BASE + 2 * i, P.girls[i]);
    P.who = -1; P.on = false;
  }
  if (!fest) { if (map_was >= 0) for (int i = 0; i < HM_SUITORS; i++) take_away(GUEST_SLOT + i); map_was = -1; return; }
  if (map_was != map) { map_was = map; return; }      /* a frame later: the game's people are placed */
  for (int who = 0; who < HM_SUITORS; who++) {
    int n = GUEST_SLOT + who;
    if (ours(SLOT_AT(n)) || g_ram[SLOT_AT(n)]) continue;
    if (present(who)) continue;
    const int *at = kGuestSpots[map == HARVEST_FESTIVAL][who];
    put(n, kSuitors[who].front, false, at[0], at[1]);
  }
}
/* he is chosen: once his word is heard, the dance starts as the girls' scripts start it */
static void choose_partner(int who, int slot)
{
  show(slot, kSuitors[who].front, false);           /* he turns to the player */
  say(who == husband() ? "Of course, dear. Like the day we met." : "Me? ...I was hoping you'd ask.");
  P.who = who; P.asked = true; P.left_out = 0;
  for (int i = 0; i < 5; i++) P.girls[i] = hm_rd16(g_ram, HM_HEARTS_BASE + 2 * i);
  s_danced_day = today();
  add_love(who, DANCE_LOVE);
}
static void partner_tick(void)
{
  if (!P.asked || s_said_pages) return;
  P.asked = false;
  /* The dance's script finds the partner by the festival's marks of the
   * five girls ($7F1F74 bits 0-4, cleared as each is talked to; the one
   * chosen keeps hers): the first one marked dances, in her own script
   * (B3:FBD7 for the first). So the first is marked alone, and she is him
   * (partner_picture). */
  hm_wr16(g_ram, HM_FLAGS_74, (uint16_t)((hm_rd16(g_ram, HM_FLAGS_74) & ~0x001F) | 0x0001));
  P.on = true;                                       /* dressed from the partner's first frame */
  if (g_ram[HM_MAP_ID] == HARVEST_FESTIVAL) {       /* the couples dance where they stand */
    hm_wr16(g_ram, HM_FLAGS_7A, (uint16_t)(hm_rd16(g_ram, HM_FLAGS_7A) | HARVEST_PARTNER_CHOSEN));
    return;
  }
  g_ram[HM_TRANSITION_MAP] = g_ram[HM_MAP_ID];      /* the square again: the dance */
  hm_wr16(g_ram, HM_WEATHER_FLAGS, (uint16_t)(hm_rd16(g_ram, HM_WEATHER_FLAGS) | 0x4000));
}
/* His own figure among the game's couples: Ann's father dances in both
 * festivals' (slot 3, with the woman of slot 4; the couples are slots 1-2,
 * 3-4 and 5-6). With him as the partner, that couple stays out of the
 * dance: their slots are let go before their figures are made, in the dark
 * the dance starts in. */
enum { FIRST_COUPLE = 1, LAST_COUPLE = 6 };
static bool left_out(uint32_t at)
{
  if (P.who < 0 || !P.on || !festival_map()) return false;
  int n = g_ram[at + SLOT_NUMBER];
  if (n < FIRST_COUPLE || n > LAST_COUPLE || !(g_ram[at + SLOT_FLAGS] & 0x02)) return false;   /* being made */
  if (n != P.left_out) {
    if (!is_him(at, P.who)) return false;
    P.left_out = n & 1 ? n + 1 : n - 1;              /* and the one dancing with him */
  }
  g_ram[at + SLOT_IN_USE] = 0;
  g_ram[at + SLOT_FLAGS] = 0;                        /* nothing made */
  return true;
}
/* in the dance, the partner's pictures (the girls' dancing set $21E-$225:
 * front, back, side, two each, then a back and a side) are his */
static bool partner_picture(uint32_t at)
{
  if (P.who < 0 || !P.on || at != SLOT_AT(PARTNER_SLOT)) return false;
  int sprite = slot16(at, SLOT_SPRITE);
  if (sprite < 0x21E || sprite > 0x225) return false;
  const Suitor *s = &kSuitors[P.who];
  static const int8_t kind[8] = { 0, 0, 1, 1, 2, 2, 1, 2 };   /* 0 front, 1 back, 2 side */
  int k = sprite - 0x21E, base = kind[k] == 0 ? s->front : kind[k] == 1 ? s->back : s->side;
  int to = base + (k < 6 ? (k & 1) : 0);
  set16(at, SLOT_SPRITE, to);
  g_ram[at + SLOT_ANIMATION] &= (uint8_t)~0x0E;      /* his own colours */
  g_ram[at + SLOT_FLAGS] |= 0x04;
  return true;
}

/* The Star Night (winter 24), as the game has it (its scripts: $B4:8000,
 * group $0F): that morning at home the player picks where to go (the
 * square, the church, the bar, the spa or the mountain top; $7F1F74 bits
 * 0-4), and in the evening the town is there. Talking to everybody at the
 * place (each sets a scene flag) ends the night, and the girl of the place
 * gets 30 more love. The men are there too, as the game has them: Eve's
 * fan and the two shipping workers at the church, Ann's father and the
 * carpenter at the bar. With him: the game's own line first (the night
 * waits for it), and then his own (kStarNight), with the same 30. */
enum { CHURCH = 0x1B, BAR = 0x1E, CHOSE_CHURCH = 0x0002, CHOSE_BAR = 0x0004 };
static const uint8_t kStarPlace[HM_SUITORS] = { CHURCH, BAR, BAR, CHURCH, CHURCH };
static bool star_night_with(int who)               /* tonight, at his place, the one chosen */
{
  int map = g_ram[HM_MAP_ID];
  uint16_t chosen = hm_rd16(g_ram, HM_FLAGS_74) & (map == CHURCH ? CHOSE_CHURCH : CHOSE_BAR);
  return date_is(WINTER, 24) && map == kStarPlace[who] && chosen;
}
static void star_night_talk(int who)
{
  int k = who == husband() ? 2 : love(who) >= EVENT_LOVE ? 1 : 0;
  say(kStarNight[who].tonight[k]);
  if (!(g_hm_suitor[who] & STARRED)) { g_hm_suitor[who] |= STARRED; add_love(who, STAR_LOVE); }
}

/* ── 5. The proposal ────────────────────────────────────────────────────
 * The Blue Feather, shown to him (ToolUsedBlueFeather calls
 * g_hm_feather_used): with his ten hearts, the house built up once and
 * nobody else, it is a yes, and the wedding is a week later. */
static bool s_feather_used;
static void (*s_prev_feather)(void);
static void feather_used(void)
{
  s_feather_used = true;
  if (s_prev_feather) s_prev_feather();
  /* promised to him (or wed): the girls are not to see it (as goddess.c) */
  if (husband() >= 0 || (g_hm_suitor_wed & WED_ENGAGED))
    hm_wr16(g_ram, HM_FLAGS_5E, (uint16_t)(hm_rd16(g_ram, HM_FLAGS_5E) & ~0x0040));
}
static void propose(int who)
{
  if (husband() == who) { say("I still keep your feather by the bed."); return; }
  if (husband() >= 0 || a_wife() || goddess_taken()) { say("A feather...? You already gave your heart to someone."); return; }
  if (g_hm_suitor_wed & WED_ENGAGED) {
    say((g_hm_suitor_wed & WED_WHO) == who + 1 ? "I'm counting the days. Only a few more!" : "A feather...? But you're engaged to someone else!");
    return;
  }
  if (love(who) < MOST_LOVE) { say("A feather...? It's pretty. But we hardly know each other yet."); return; }
  if (!(hm_rd16(g_ram, HM_FLAGS_64) & 0x0040)) { say("A Blue Feather... for me? Oh... but where would we live? Your house is so small."); return; }
  g_hm_suitor_wed = (uint8_t)((who + 1) | WED_ENGAGED | 7 << WED_NIGHTS_SHIFT);
  say(kYes[who]);
}

/* ── 6. The wedding ─────────────────────────────────────────────────────
 * A week after the proposal, the next time the player is on the farm and
 * free, the game's own wedding plays (the scene in front of the church,
 * map $2D, event group $1E), as goddess.c does it: its first script picks
 * the bride by the wife's bit, so Maria's is lent for that moment and
 * taken back as soon as the scene is on. The bride's slot (1, Maria's
 * wedding pictures $330-$333) shows him instead (his front frames). */
enum {
  WEDDING_MAP = 0x2D, LENT_WIFE = 0x0001,
  SLOT_BRIDE = 1, BRIDE_SPRITES = 0x330,
  GROUP_1E_FROM = 0xB4967A, GROUP_1E_TO = 0xB49A3F,
};
static enum { NO_WEDDING, WEDDING_ASKED, WEDDING_ON } s_wedding;
static unsigned s_wedding_frames;
static void (*s_prev_picture)(uint8_t *ram, uint32_t at);
static bool s_lent_for_ending;
static void dressed(uint8_t *ram, uint32_t at);
static bool wedding_ann(uint32_t at);

static void wedding_tick(void)
{
  uint8_t *ram = g_ram;
  int map = ram[HM_MAP_ID];
  if (s_wedding == NO_WEDDING) {
    if (!(g_hm_suitor_wed & WED_ENGAGED) || (g_hm_suitor_wed >> WED_NIGHTS_SHIFT)) return;
    if (map > 3 || !player_free(false) || a_wife()) return;
    if (town_day()) return;                          /* the town's own days (its festivals): the day after */
    hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) | LENT_WIFE));
    ram[HM_TRANSITION_MAP] = WEDDING_MAP;
    hm_wr16(ram, HM_WEATHER_FLAGS, (uint16_t)(hm_rd16(ram, HM_WEATHER_FLAGS) | 0x4000));
    s_wedding = WEDDING_ASKED;
    s_wedding_frames = 0;
    return;
  }
  s_wedding_frames++;
  bool town = map >= 4 && map <= 7;
  if (s_wedding == WEDDING_ASKED) {
    uint32_t bride = SLOT_AT(SLOT_BRIDE);
    uint32_t script = script_of(bride);
    if (town && ram[bride] && script >= GROUP_1E_FROM && script < GROUP_1E_TO) {
      hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) & ~LENT_WIFE));   /* given back */
      g_hm_suitor_wed = (uint8_t)((g_hm_suitor_wed & WED_WHO) | WED_MARRIED);
      s_wedding = WEDDING_ON;
    } else if (s_wedding_frames > 600) {             /* it never came: give the bit back, try again later */
      hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) & ~LENT_WIFE));
      s_wedding = NO_WEDDING;
    }
    return;
  }
  if (!town) s_wedding = NO_WEDDING;                 /* the scene is over (the next morning at home, as the game has it) */
}

/* ── 7. Married life ────────────────────────────────────────────────────
 * As the game's own wife (watched in tests, her scripts traced: group $43
 * in the house, $44 on the farm, $7F1F66 telling whose): the scripts put
 * her straight in her place by the hour (PlaceSlot, never walking): in the
 * kitchen in the morning, at her chores at (360, 360) on the farm about
 * midday, home again in the afternoon, in bed from 18:00.
 *
 * For him, the game runs Maria's: as a map comes in (the house, the farm,
 * the tool shed; g_hm_map_events), Maria's bit and his love as hers are
 * lent for the map's routine only, so the game places "the wife" in slot
 * $13, and given back at once (Maria goes on with her own life in town).
 * Her pictures there are his (wife_picture, from the picture hook). So he
 * is where she would be, when she would be, as still as she is; he walks
 * only helping on the farm, with "the wife helps" (wife.c, which takes him
 * as the wife: wife_stand_in).
 *
 * The night the child is born the game would have the wife in bed ($7F1F6E
 * bit $10, group $1F as the house comes in): not for him; the Harvest
 * Sprites come instead (the children, below). */
typedef struct { int x, y; } Spot;
/* The house has three sizes (maps $15, $16, $17: built, extended once,
 * twice), each with its door somewhere else: the door is where the player
 * stands when he has just come in (house_door_tick), until then the size's
 * likely place (the visitor of the original's birth comes in at (128, 200)
 * in the largest). */
static Spot s_house_door[3] = { { 0x78, 0xC0 }, { 0x78, 0xC0 }, { 128, 200 } };
static Spot house_door(void) { int m = g_ram[HM_MAP_ID]; return s_house_door[m >= 0x15 && m <= 0x17 ? m - 0x15 : 0]; }
static void house_door_tick(void)
{
  static int map_was = -1; static bool learned;
  int map = g_ram[HM_MAP_ID];
  if (map != map_was) { map_was = map; learned = false; }
  if (learned || !in_house() || !(hm_rd16(g_ram, HM_FLAGS_5A) & 0x8000) || g_ram[HM_INPUT_STATE] != 1) return;
  learned = true;
  int x = hm_rd16(g_ram, HM_PLAYER_X), y = hm_rd16(g_ram, HM_PLAYER_Y);
  if (y >= 160) s_house_door[map - 0x15] = (Spot){ x, y };   /* came in by the door (not woken up in bed) */
}
enum { STAND_IN = 0 /* Maria's scripts */, LEAST_WIFE_LOVE = 200, MOST_GIRL_LOVE = 999 };
static bool home_map(int map) { return map <= 3 || (map >= 0x15 && map <= 0x17) || map == 0x2C; }
static bool married_to_him(void) { return husband() >= 0 && !a_wife() && s_wedding == NO_WEDDING && !s_lent_for_ending; }
static struct { bool lent; uint16_t flags66, flags6e, hearts, age; uint32_t age_at; } L;
/* the child the Sprites are to bring: the second if there is one (60 days
 * from its start: born, for the game), else the first; its age's address */
enum { BIRTH_DAYS = 0x0010, FIRST_CHILD = 0x0004, SECOND_CHILD = 0x0008, BORN_AT = 60 };
static uint32_t newborn_age(void)
{
  uint16_t kids = hm_rd16(g_ram, HM_FLAGS_6E);
  if ((kids & SECOND_CHILD) && hm_rd16(g_ram, HM_KID2_AGE) >= BORN_AT) return HM_KID2_AGE;
  return (kids & FIRST_CHILD) ? HM_KID1_AGE : 0;
}
static void (*s_prev_map_events)(uint8_t *ram, bool done);
static void ending_tick(void);
static void suitors_map_events(uint8_t *ram, bool done)
{
  if (!done) {
    if (s_prev_map_events) s_prev_map_events(ram, false);
    if (g_cfg.male_suitors && hm_diary_loaded(ram)) ending_tick();   /* the ending starts as the house comes in */
    L.lent = g_cfg.male_suitors && married_to_him() && home_map(ram[HM_MAP_ID]);
    if (!L.lent) return;
    L.flags66 = hm_rd16(ram, HM_FLAGS_66); L.flags6e = hm_rd16(ram, HM_FLAGS_6E); L.hearts = hm_rd16(ram, HM_HEARTS_BASE);
    int l = love(husband());                         /* never below 200: the wife's scripts would have her leave */
    hm_wr16(ram, HM_FLAGS_66, (uint16_t)(L.flags66 | (1u << STAND_IN)));
    hm_wr16(ram, HM_HEARTS_BASE, (uint16_t)(l < LEAST_WIFE_LOVE ? LEAST_WIFE_LOVE : l > MOST_GIRL_LOVE ? MOST_GIRL_LOVE : l));
    hm_wr16(ram, HM_FLAGS_6E, (uint16_t)(L.flags6e & ~BIRTH_DAYS));   /* no wife in bed: his child is adopted */
    L.age_at = (L.flags6e & BIRTH_DAYS) ? newborn_age() : 0;   /* and not in the crib before the Sprites bring it */
    if (L.age_at) { L.age = hm_rd16(ram, L.age_at); hm_wr16(ram, L.age_at, BORN_AT - 1); }
    return;
  }
  if (L.lent) {
    L.lent = false;
    hm_wr16(ram, HM_FLAGS_66, L.flags66);
    hm_wr16(ram, HM_HEARTS_BASE, L.hearts);
    hm_wr16(ram, HM_FLAGS_6E, (uint16_t)((hm_rd16(ram, HM_FLAGS_6E) & ~BIRTH_DAYS) | (L.flags6e & BIRTH_DAYS)));
    if (L.age_at) hm_wr16(ram, L.age_at, L.age);
  }
  if (s_prev_map_events) s_prev_map_events(ram, true);
}
/* the wife's slot, run by her scripts ($B5:8000-$A1FF, as wife.c's) */
static bool wife_slot(uint32_t at)
{
  uint32_t pc = script_of(at);
  return at == SLOT_AT(HUSBAND_SLOT) && g_ram[at] && pc >= 0xB58000 && pc < 0xB5A200;
}
/* In bed (from 18:00) the game shows only the wife's head: one 16 x 16
 * piece ($2F1) on the pillow, the blanket (the map's own tiles, in front of
 * the objects) covering the rest. For him, his side picture in that place:
 * his head lies on the pillow in profile, as hers, and the blanket covers
 * his body. */
enum { BED_HEAD = 0x2F1, WIFE_TURNED = 0x233, WIFE_TURNED_2 = 0x258 };   /* the ending's turned poses */
/* her pictures as his. The wife's set ($2E2-$2F7): front, back, side, two
 * each, then her gestures (as the front), her chores at $2EC (as his side,
 * at work), her back at $2F0-$2F7 but $2F1, her head in bed (from 18:00: his
 * side picture); and Maria's own
 * ($21E-$225, "her old clothes" of wife.c): front, back, side. -1: not hers */
static int wife_picture(const Suitor *s, int sprite)
{
  if (sprite == WIFE_TURNED || sprite == WIFE_TURNED_2 || sprite == WIFE_TURNED_2 + 1) return s->side;   /* her poses of the ending */
  if (sprite >= 0x2E2 && sprite <= BED_HEAD) {        /* (after it, $2F2-$2F7, the child's) */
    int k = sprite - 0x2E2;
    if (sprite == BED_HEAD) return s->side;          /* in bed: his side picture, the blanket over his body */
    int base = k < 2 ? s->front : k < 4 ? s->back : k < 6 ? s->side : k < 10 ? s->front : k < 14 ? s->side : s->back;
    return base + (k & 1);
  }
  if (sprite >= 0x21E && sprite <= 0x225) {
    static const int8_t kind[8] = { 0, 0, 1, 1, 2, 2, 1, 2 };
    int k = sprite - 0x21E;
    return (kind[k] == 0 ? s->front : kind[k] == 1 ? s->back : s->side) + (k < 6 ? (k & 1) : 0);
  }
  return -1;
}
/* every frame: wife.c takes him as the wife */
static void married_tick(void)
{
  if (married_to_him()) wife_stand_in(STAND_IN, love(husband()) > MOST_GIRL_LOVE ? MOST_GIRL_LOVE : love(husband()));
  else wife_stand_in(-1, 0);
}

/* ── 8. The children ────────────────────────────────────────────────────
 * The game's own counting (WifePregnancyAndChildren, src/people.c): it
 * finds the wife by her bit in $7F1F66 and her love among the girls'; for
 * that routine only, Maria's bit and love are lent to him (as goddess.c
 * does for the Goddess). The nights until the wedding are counted here
 * too. When the child "is born" ($7F1F6E bit $10, the days the wife would
 * be in bed), there is no bed: the next time the player is home, the
 * Harvest Sprites bring the baby, and only then the bit is cleared. */
enum { ELF_FRONT = 0x309, BABY_SPRITE = 0x300 };
static void (*s_prev_night)(uint8_t *ram, bool done);
static bool s_lent_for_night;
static uint16_t s_marias_love, s_children_before;
static bool s_adoption_due;
static bool s_talk_of_child;                         /* a child on its way: he talks of it (adoption_tick) */
/* what the house has come to, for what he says (kMarried): the children
 * home (born for the game, and brought by the Sprites), or one on its way */
static int children(void)
{
  uint16_t kids = hm_rd16(g_ram, HM_FLAGS_6E);
  int home = 0;
  bool coming = s_adoption_due || (kids & BIRTH_DAYS);
  if (kids & FIRST_CHILD) { if (hm_rd16(g_ram, HM_KID1_AGE) >= BORN_AT) home++; else coming = true; }
  if (kids & SECOND_CHILD) { if (hm_rd16(g_ram, HM_KID2_AGE) >= BORN_AT) home++; else coming = true; }
  if ((kids & BIRTH_DAYS) && home) home--;           /* born, for the game: not here before the Sprites */
  return home >= 2 ? TWO_CHILDREN : home ? ONE_CHILD : coming ? CHILD_COMING : NO_CHILD;
}
static void suitors_night(uint8_t *ram, bool done)
{
  if (s_prev_night) s_prev_night(ram, done);
  if (!done) {
    if (g_hm_suitor_wed & WED_ENGAGED) {            /* a night closer to the wedding */
      int nights = g_hm_suitor_wed >> WED_NIGHTS_SHIFT;
      if (nights) g_hm_suitor_wed = (uint8_t)((g_hm_suitor_wed & 0x1F) | (nights - 1) << WED_NIGHTS_SHIFT);
    }
    int who = husband();
    s_lent_for_night = who >= 0 && !a_wife();
    if (!s_lent_for_night) return;
    s_marias_love = hm_rd16(ram, HM_HEARTS_BASE);
    s_children_before = hm_rd16(ram, HM_FLAGS_6E) & 0x000C;
    hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) | LENT_WIFE));
    hm_wr16(ram, HM_HEARTS_BASE, (uint16_t)(love(who) < MOST_GIRL_LOVE ? love(who) : MOST_GIRL_LOVE));
  } else if (s_lent_for_night) {
    s_lent_for_night = false;
    if ((hm_rd16(ram, HM_FLAGS_6E) & 0x000C) != s_children_before) s_talk_of_child = true;   /* a child on its way */
    hm_wr16(ram, HM_FLAGS_66, (uint16_t)(hm_rd16(ram, HM_FLAGS_66) & ~LENT_WIFE));
    hm_wr16(ram, HM_HEARTS_BASE, s_marias_love);
    if (hm_rd16(ram, HM_FLAGS_6E) & BIRTH_DAYS) s_adoption_due = true;   /* a child: adopted, not born (the bit stays,
                                                     * kept in the diary, until the Harvest Sprites have come) */
  }
}
/* As the original's birth (watched in a test: the largest house, the
 * wife in bed, a visitor coming in at the door, then the names screen for
 * the baby), with the Harvest Sprites instead. Until they have come, the
 * game's child is kept out of the crib (its age lent a day short to the
 * map's events, suitors_map_events). Then: a knock, and two of them come
 * in by the house's door, hopping, the baby between them; they talk; they
 * hop on to the crib ((390, 152) in the house extended twice, the only one
 * children are born in), the camera going along with them as the game's
 * scenes move it (Event_MapScrolling), and lay the baby in it, as the game
 * shows its child ($301); they say goodbye and hop back out by the door,
 * the way they came, the camera back on the player. Then the baby's name,
 * on the game's names screen (as after the birth: $099F = 5 or 6), and
 * back in the house the baby in the crib is the game's own child.
 * Nobody comes or goes but by the door.
 * The morning after the night the game counts a child on its way, the
 * husband says what he has been thinking, as a wife tells her news. */
enum { HOP = 8, ROOM = 40, CRIB_X = 390, CRIB_Y = 152, BABY_IN_CRIB = 0x301, NAME_FIRST_CHILD = 5 };
static struct { int stage; unsigned frames; int x, y, tx, ty, panned; bool camera_along; } A;
/* their way round the walls (find_way): not kept in a save state */
enum { WAY_MAX = 48, GRID = 8, GRID_W = 128, GRID_H = 128 };
static struct { int n, at, tx, ty; int pt[WAY_MAX][2]; } W;
/* the two of them (and the baby they carry) a step towards (A.tx, A.ty): true once there */
static int spread(void);
static void find_way(int fx, int fy, int tx, int ty);
/* a place to stop on free ground, the nearest to (x, y) (not on furniture) */
static void free_spot(int *x, int *y)
{
  for (int r = 0; r <= 48; r += 4)
    for (int dy = -r; dy <= r; dy += 4)
      for (int dx = -r; dx <= r; dx += 4)
        if ((abs(dx) == r || abs(dy) == r) && free_ground(*x + dx, *y + dy)) { *x += dx; *y += dy; return; }
}
static bool hop_on(bool carrying)
{
  A.frames++;
  if (W.n == 0 || W.tx != A.tx || W.ty != A.ty) find_way(A.x, A.y, A.tx, A.ty);   /* a new goal: its way */
  int wx = W.pt[W.at][0], wy = W.pt[W.at][1];
  if (A.x != wx) A.x += A.x < wx ? 1 : -1;         /* one stretch at a time: straight, round the walls */
  else if (A.y != wy) A.y += A.y < wy ? 1 : -1;
  if (A.x == wx && A.y == wy && W.at < W.n - 1) W.at++;
  int hop = (A.frames / HOP) % 2 ? -2 : 0, off = spread(), behind = 0;
  if (off < 7 && free_ground(A.x, A.y + 14)) { off = 0; behind = 14; }   /* too narrow side by side: one behind the other */
  set16(SLOT_AT(VISITOR_SLOT), SLOT_X, A.x - off); set16(SLOT_AT(VISITOR_SLOT), SLOT_Y, A.y + hop);
  set16(SLOT_AT(HELPER_SLOT), SLOT_X, A.x + off);  set16(SLOT_AT(HELPER_SLOT), SLOT_Y, A.y + behind - hop - 2);
  if (carrying) { set16(SLOT_AT(BABY_SLOT), SLOT_X, A.x); set16(SLOT_AT(BABY_SLOT), SLOT_Y, A.y - 4); }
  return A.x == A.tx && A.y == A.ty;
}
/* Their way: round the walls, as anybody walks (the house extended twice has
 * a wall between the kitchen and the bedroom, open only along the bottom):
 * a way found on the free ground, 8 pixels a step, from where they are to
 * (A.tx, A.ty), as a few straight stretches. Not kept in a save state: it is
 * found again from where they are. */
static void find_way(int fx, int fy, int tx, int ty)
{
  static int16_t from[GRID_W * GRID_H];
  static int q[GRID_W * GRID_H];
  int ox = ((tx % GRID) + GRID) % GRID, oy = ((ty % GRID) + GRID) % GRID;
  int sx = (fx - ox + GRID / 2) / GRID, sy = (fy - oy + GRID / 2) / GRID, gx = (tx - ox) / GRID, gy = (ty - oy) / GRID;
  W.n = 0; W.at = 0; W.tx = tx; W.ty = ty;
  if (sx < 0 || sy < 0 || gx < 0 || gy < 0 || sx >= GRID_W || sy >= GRID_H || gx >= GRID_W || gy >= GRID_H) goto straight;
  for (int i = 0; i < GRID_W * GRID_H; i++) from[i] = -1;
  int head = 0, tail = 0, start = sy * GRID_W + sx, goal = gy * GRID_W + gx;
  from[start] = (int16_t)start; q[tail++] = start;
  while (head < tail && from[goal] < 0) {
    int c = q[head++], cx = c % GRID_W, cy = c / GRID_W;
    static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int k = 0; k < 4; k++) {
      int nx = cx + D[k][0], ny = cy + D[k][1];
      if (nx < 0 || ny < 0 || nx >= GRID_W || ny >= GRID_H) continue;
      int nc = ny * GRID_W + nx;
      if (from[nc] >= 0) continue;
      if (nc != goal && !free_ground(nx * GRID + ox, ny * GRID + oy)) continue;   /* the door's tiles are not free: */
      from[nc] = (int16_t)c; q[tail++] = nc;                                     /* only where they start or end */
    }
  }
  if (from[goal] < 0) goto straight;
  {
    int cells[GRID_W * 2], n = 0;                     /* back from the goal: the corners only */
    for (int c = goal; c != start && n < GRID_W * 2; c = from[c]) cells[n++] = c;
    int dir_was = -1;
    for (int i = n - 1; i >= 0 && W.n < WAY_MAX - 1; i--) {
      int c = cells[i], prev = i == n - 1 ? start : cells[i + 1];
      int dir = c - prev;
      if (dir != dir_was && i != n - 1) { W.pt[W.n][0] = (prev % GRID_W) * GRID + ox; W.pt[W.n][1] = (prev / GRID_W) * GRID + oy; W.n++; }
      dir_was = dir;
    }
  }
straight:
  W.pt[W.n][0] = tx; W.pt[W.n][1] = ty; W.n++;
}
/* how far apart the two of them walk: side by side, closer in a narrow way */
static int spread(void)
{
  for (int off = 14; off > 0; off -= 7)
    if (free_ground(A.x - off, A.y) && free_ground(A.x + off, A.y)) return off;
  return 0;
}
/* the camera moving by itself, a pixel a frame, as Event_MapScrolling has
 * it ($087C, $087E, $0880; AutoMapScrolling): by `by` pixels (within the
 * map) */
static int pan_camera(int by)
{
  int at = hm_rd16(g_ram, HM_CAMERA_X), lo = hm_rd16(g_ram, HM_CAM_MIN_X), hi = hm_rd16(g_ram, HM_CAM_MAX_X);
  if (at + by > hi) by = hi - at;
  if (at + by < lo) by = lo - at;
  if (by > 255) by = 255;
  if (by < -255) by = -255;
  hm_wr16(g_ram, HM_CAMERA_SPEED_X, (uint16_t)(by < 0 ? -1 : 1));
  hm_wr16(g_ram, HM_CAMERA_SPEED_Y, 0);
  g_ram[HM_CAMERA_FRAMES] = (uint8_t)(by < 0 ? -by : by);
  return by;
}
static void adoption_over(void)
{
  take_away(HELPER_SLOT); take_away(VISITOR_SLOT); take_away(BABY_SLOT);
  if (A.camera_along) { A.camera_along = false; pan_camera(-A.panned); }
  release_player();
  A.stage = 0;
}
static void adoption_tick(void)
{
  int who = husband();
  if (who < 0) { s_adoption_due = s_talk_of_child = false; A.stage = 0; return; }
  if (hm_rd16(g_ram, HM_FLAGS_6E) & BIRTH_DAYS) s_adoption_due = true;   /* also from a loaded diary */
  if (s_talk_of_child && (on_farm() || in_house()) && player_free(false) && !A.stage) {
    s_talk_of_child = false;
    if (hm_rd16(g_ram, HM_FLAGS_6E) & SECOND_CHILD) {   /* the second: one is home already */
      say("I've been thinking... Our little one is growing so fast, and keeps asking for someone to play with. What if we gave a home to another child?");
      say("I'll ask the Harvest Sprites again. They said they'd come back if we ever asked. It may take a season.");
    } else {
      say("I've been thinking... This house is big enough now, and there's so much love in it. What if we gave a home to a child who has none?");
      say("The Harvest Sprites know every little one in the valley. I'll ask them. It may take a season.");
    }
    return;
  }
  if (!s_adoption_due && !A.stage) return;
  if (!in_house()) {                                 /* the house left before the end: they come again next time */
    if (A.stage) adoption_over();
    return;
  }
  switch (A.stage) {
  case 0:                                            /* a knock: they come in by the door */
    if (!player_free(false)) return;
    A.x = house_door().x; A.y = house_door().y + 8; A.frames = 0; A.camera_along = false;
    put(VISITOR_SLOT, ELF_FRONT, false, A.x - 14, A.y);
    put(HELPER_SLOT, ELF_FRONT, true, A.x + 14, A.y);
    put(BABY_SLOT, BABY_SPRITE, false, A.x, A.y - 4);
    A.tx = A.x; A.ty = A.y - ROOM; free_spot(&A.tx, &A.ty);
    hold_player();                                 /* the player waits, as in the game's scenes */
    A.stage = 1;
    return;
  case 1:                                            /* hopping in */
    hold_player();
    if (!hop_on(true)) return;
    say("Knock, knock! The Harvest Sprites come in, holding something wrapped in leaves.");
    say("\"We heard there's a farm here with a lot of love and no baby. This little one has no family. Will you take care of it?\"");
    A.tx = CRIB_X; A.ty = CRIB_Y + 24; free_spot(&A.tx, &A.ty);
    A.stage = 2;
    return;
  case 2:                                            /* on to the crib, the camera along */
    hold_player();
    if (s_said_pages) return;
    if (!A.camera_along) { A.camera_along = true; A.panned = pan_camera(CRIB_X + 40 - 256 - hm_rd16(g_ram, HM_CAMERA_X)); }
    if (!hop_on(true)) return;
    show(BABY_SLOT, BABY_IN_CRIB, false);            /* in the crib, as the game shows its child (the same slot and object:
                                                      * made again, the one carried would be left at the crib's foot) */
    set16(SLOT_AT(BABY_SLOT), SLOT_X, CRIB_X); set16(SLOT_AT(BABY_SLOT), SLOT_Y, CRIB_Y);
    say("The Harvest Sprites lay the little one in the crib, very gently.");
    say(newborn_age() == HM_KID2_AGE ? kCrib2[who] : kCrib[who]);
    say("The Harvest Sprites wave goodbye.");
    A.tx = house_door().x; A.ty = house_door().y - ROOM; free_spot(&A.tx, &A.ty);
    A.stage = 3;
    return;
  case 3:                                            /* back to the door, the camera back on the player... */
    hold_player();
    if (s_said_pages) return;
    if (A.camera_along) { A.camera_along = false; pan_camera(-A.panned); }
    if (!hop_on(false)) return;
    A.ty = house_door().y + 8;
    A.stage = 4;
    return;
  case 4:                                            /* ...and out by it */
    hold_player();
    if (!hop_on(false)) return;
    take_away(VISITOR_SLOT); take_away(HELPER_SLOT);
    say("\"What shall we call our little one?\"");
    A.stage = 5;
    return;
  case 5:                                            /* the name, and the baby is the game's child */
    if (s_said_pages) return;
    release_player();
    g_ram[HM_NAME_FOR] = (uint8_t)(NAME_FIRST_CHILD + (newborn_age() == HM_KID2_AGE));
    g_ram[HM_TRANSITION_MAP] = g_ram[HM_MAP_ID];   /* back here after the names screen */
    hm_wr16(g_ram, HM_TRANSITION_X, hm_rd16(g_ram, HM_PLAYER_X));
    hm_wr16(g_ram, HM_TRANSITION_Y, hm_rd16(g_ram, HM_PLAYER_Y));
    hm_wr16(g_ram, HM_WEATHER_FLAGS, (uint16_t)(hm_rd16(g_ram, HM_WEATHER_FLAGS) | 0x2000));   /* GameLoop: the names screen */
    hm_wr16(g_ram, HM_FLAGS_6E, (uint16_t)(hm_rd16(g_ram, HM_FLAGS_6E) & ~BIRTH_DAYS));   /* the child is home */
    s_adoption_due = false;
    A.stage = 0;
    return;
  }
}

/* ── 9. The ending ──────────────────────────────────────────────────────
 * The ending (summer 30 of the third year: StartEnding, src/animals.c,
 * event group $2E) walks the wife and her family through the farm and the
 * town by the wife's bit. For him, a girl's bit is lent for the whole last
 * day (the ending ends the game), and wherever the scenes show the wife
 * (her pictures in the ending, $2E2-$2EF, coloured by the girl) they
 * show him: front, back and side as she faces, in his own colours. It is
 * lent once the night is over: the night writes the diary, and in a diary
 * the bit would be the girl's own, the wife when it is opened again. */
static bool last_day(void) { return g_ram[HM_YEAR] == 2 && g_ram[HM_SEASON] == 1 && g_ram[HM_DAY] == 30; }
static bool ending_day(void) { return last_day() && !g_hm_no_ending; }   /* (the endless game: past it, a day like any other) */
/* Each girl's ending walks the couple to her own people (by her bit:
 * Maria's family at the mayor's house and the church; Ann's, the store,
 * then her father at the church; Nina's flower field; Ellen's pasture,
 * then her grandmother by the tree house on the mountain; Eve's, the
 * carpenters' tent by the lake, where the carpenter and the old man of the
 * mountain wait at the fire). The bit lent is the girl whose walk ends
 * where his people are, and they are put there (ending_people):
 *   the visitor: Eve's walk, to the lake where he wrote his song; Eve
 *     herself there (in the old man's place), with the carpenter, one of
 *     the bar's regulars;
 *   the carpenter: Eve's walk, to his brother at their tent;
 *   Ann's father: Ann's walk, to his store, then to Ann at the church (in
 *     her father's place);
 *   the shipper, the trainee: Eve's walk too, to the mountain where the
 *     trainee once got lost; the other waits at the fire (in the old
 *     man's place). (Not Ellen's: she rides her horse there, one picture
 *     of the two.) */
enum { GIRL_ANN = 0x0002, GIRL_EVE = 0x0010 };
static const uint16_t kEndingGirl[HM_SUITORS] = { GIRL_EVE, GIRL_EVE, GIRL_ANN, GIRL_EVE, GIRL_EVE };
static uint32_t s_ending_him;
static void ending_tick(void)
{
  int who = husband();
  /* the bit there already: a diary that night's by a version before 1.7.2, or
   * a state of the last day. With him for a husband, it is the one lent */
  if (!s_lent_for_ending && last_day() && who >= 0 && !goddess_taken() &&
      (hm_rd16(g_ram, HM_FLAGS_66) & 0x001F) == kEndingGirl[who]) s_lent_for_ending = true;
  if (s_lent_for_ending && !ending_day()) {          /* the game goes on: given back, or she would be his wife too */
    s_lent_for_ending = false;
    if (who >= 0) hm_wr16(g_ram, HM_FLAGS_66, (uint16_t)(hm_rd16(g_ram, HM_FLAGS_66) & ~kEndingGirl[who]));
  }
  if (s_lent_for_ending) {                           /* a slot freed is nobody's now */
    for (int n = 0; n < SLOT_COUNT; n++) if (!g_ram[SLOT_AT(n)]) s_ending_him &= ~(1u << n);
    return;
  }
  if (!ending_day() || who < 0 || a_wife() || (g_ram[HM_TIME_RUNNING] & 2)) return;   /* (& 2: the night, the diary not written yet) */
  s_lent_for_ending = true;
  hm_wr16(g_ram, HM_FLAGS_66, (uint16_t)(hm_rd16(g_ram, HM_FLAGS_66) | kEndingGirl[who]));
}
/* (g_hm_auto_text) his last words, by his love: the game asks the girl whose
 * bit is lent. (Her love is not lent him too: the ending's list shows it,
 * and the achievements take a girl's 200 for her heart event.) */
static uint16_t (*s_prev_auto_text)(uint8_t *ram, uint16_t text);
static uint16_t ending_words(uint8_t *ram, uint16_t text)
{
  if (s_prev_auto_text) text = s_prev_auto_text(ram, text);
  return s_lent_for_ending && husband() >= 0 ? wife_last_words(text, love(husband())) : text;
}
/* his people in the ending's scenes: someone of the walk's (six pictures
 * each: front, back, side, two frames each) shown as one of his, frame for
 * frame; Ann in her father's place (ann_picture) */
static void ensure_shown(uint32_t at);
static int ann_picture(int sprite);
enum { OLD_MAN_FROM = 0x27C, EVE_FROM = 0x244, SHIPPER_FROM = 0x270, TRAINEE_FROM = 0x276 };
/* the slots shown as him (the wife's pictures made his): a slot keeps its
 * mark from map to map as long as it shows him; freed, or showing someone
 * else, it loses it (ending_people, ending_tick) */
static int slot_number(uint32_t at) { return (int)((at - SLOT_AT(0)) / (SLOT_AT(1) - SLOT_AT(0))); }
static void ending_him(uint32_t at) { s_ending_him |= 1u << slot_number(at); }
static bool ending_people(uint32_t at)
{
  static const int kFrom[HM_SUITORS] = { OLD_MAN_FROM, 0, DAD_FROM, OLD_MAN_FROM, OLD_MAN_FROM };
  static const int kTo[HM_SUITORS] = { EVE_FROM, 0, ANN_FROM, TRAINEE_FROM, SHIPPER_FROM };
  int who = husband();
  if (!s_lent_for_ending || who < 0 || !kFrom[who] || ours(at)) return false;
  int sprite = slot16(at, SLOT_SPRITE), last = who == 2 ? DAD_TO : kFrom[who] + 5;
  uint32_t bit = 1u << slot_number(at);
  if (sprite < kSuitors[who].sprite_from || sprite > kSuitors[who].sprite_to) s_ending_him &= ~bit;   /* someone else now */
  else if (s_ending_him & bit) return false;         /* him (Ann's father as the wife), not her father */
  int to_last = who == 2 ? ANN_TO : kTo[who] + 5;
  if (sprite >= kTo[who] && sprite <= to_last) { ensure_shown(at); return false; }
  if (sprite < kFrom[who] || sprite > last) return false;
  set16(at, SLOT_SPRITE, who == 2 ? ann_picture(sprite) : kTo[who] + (sprite - kFrom[who]));
  g_ram[at + SLOT_ANIMATION] &= (uint8_t)~0x0E;      /* their own colours */
  g_ram[at + SLOT_FLAGS] |= 0x04;
  return true;
}
/* a picture given to a game's slot shows only once its object takes it:
 * the game does not change an object's picture while pieces of it are still
 * being loaded (ChangeGameObjectSprite, src/objects.c), nor try again; so,
 * until the object shows the slot's picture, it is asked again (as
 * goddess.c's Imp) */
static void ensure_shown(uint32_t at)
{
  if (g_ram[at + SLOT_FLAGS] & 0x02) return;         /* its object not made yet */
  int obj = slot16(at, SLOT_OBJECT);
  if (obj < 0 || obj >= 40) return;
  uint32_t rec = HM_GAME_OBJECTS + 0x24u * (uint32_t)obj;
  if (!hm_rd16(g_ram, rec) || hm_rd16(g_ram, rec + 2) == slot16(at, SLOT_SPRITE)) return;
  g_ram[at + SLOT_LAST_SPRITE] ^= 1;
  g_ram[at + SLOT_FLAGS] |= 0x04;
}
/* Wednesdays and Fridays her father keeps the store himself, as before
 * the wedding: from 11:00 (after a morning's help on the farm, wife.c) to
 * 17:00 he is not at home or on the farm, and Ann has her own day (she
 * keeps the store until he comes). */
enum { DAD_GOES_FROM = 11 };
static bool dad_store_day(void) { int d = g_ram[HM_WEEKDAY]; return d == 3 || d == 5; }
static bool ann_at_store(void)
{
  return husband() == 2 && !a_wife() && !town_day() && g_ram[HM_WEEKDAY] != 0 && g_ram[HM_WEEKDAY] != 6 &&
         g_ram[HM_HOUR] >= STORE_FROM && g_ram[HM_HOUR] < (dad_store_day() ? DAD_GOES_FROM : STORE_TO);
}
static bool dad_at_store(void)
{
  return husband() == 2 && !a_wife() && !town_day() && dad_store_day() &&
         g_ram[HM_HOUR] >= DAD_GOES_FROM && g_ram[HM_HOUR] < STORE_TO;
}
/* Thanksgiving (winter 10) before 17:00 the town's people are out (group
 * $27): Ann's father by his store, the trainee, Eve's fan. Married to one
 * of them, that one is him: out with them, not at home. */
static bool husband_in_town(void)
{
  int h = husband();
  return (h == 0 || h == 2 || h == 4) && date_is(WINTER, 10) && g_ram[HM_HOUR] < 17;
}
/* (from the picture hook) the wife's place at home empty while he is out:
 * at the store (his days) or in town */
static bool husband_away(uint32_t at)
{
  if (!married_to_him() || !wife_slot(at) || !home_map(g_ram[HM_MAP_ID]) || (!dad_at_store() && !husband_in_town())) return false;
  if (g_ram[at + SLOT_FLAGS] & 0x40) { g_ram[at + SLOT_IN_USE] = 0; return true; }
  g_ram[at + SLOT_FLAGS] |= 0x40;
  return true;
}
/* (from the picture hook) the game's own him, in his places (the bar at
 * night, the town, the mountain, the store): gone. The wife's day is his
 * (married_tick): at home, and about midday at her chores on the farm; so
 * he is not out there, but at the store on his days, in town on
 * Thanksgiving and with the town on its days (then the one out there is
 * him). */
static bool husband_elsewhere(uint32_t at)
{
  int h = husband();
  if (!married_to_him() || wife_slot(at) || ours(at) || !is_him(at, h)) return false;
  if (dad_at_store() || husband_in_town() || town_day()) return false;
  if (g_ram[at + SLOT_FLAGS] & 0x40) { g_ram[at + SLOT_IN_USE] = 0; return true; }
  g_ram[at + SLOT_FLAGS] |= 0x40;
  return true;
}
/* her father's pictures as hers: front, back, side, two each, then a side */
static int ann_picture(int sprite) { int k = sprite - DAD_FROM; return ANN_FROM + (k < 6 ? k : 4); }
/* (from the picture hook) the slot at the counter is her; her own elsewhere is
 * let go while she is at the store. True: handled. */
static bool ann_store_picture(uint32_t at)
{
  if (husband() != 2 || a_wife() || !married_to_him()) return false;
  int sprite = slot16(at, SLOT_SPRITE), map = g_ram[HM_MAP_ID];
  if (dad_store_day() && g_ram[HM_HOUR] >= DAD_GOES_FROM) return false;   /* he keeps it: the store and Ann as the game has them */
  if (map == STORE_MAP && sprite >= DAD_FROM && sprite <= DAD_TO && !wife_slot(at)) {
    s_counter_slot = at;
    set16(at, SLOT_SPRITE, ann_picture(sprite));
    g_ram[at + SLOT_FLAGS] |= 0x04;
    return true;
  }
  if (map == STORE_MAP && at == s_counter_slot) { ensure_shown(at); return false; }
  if (sprite < ANN_FROM || sprite > ANN_TO || ours(at) || (map == STORE_MAP && at == s_counter_slot)) return false;
  bool her_places = (map >= 4 && map <= 7) || map == STORE_MAP + 1;   /* the town, her family's house: her routine's places */
  if (map != STORE_MAP && !(ann_at_store() && her_places)) return false;   /* (scenes elsewhere left alone) */
  if (g_ram[at + SLOT_FLAGS] & 0x40) { g_ram[at + SLOT_IN_USE] = 0; return true; }   /* her own: gone (as take_away) */
  g_ram[at + SLOT_FLAGS] |= 0x40;
  return true;
}

/* g_hm_slot_picture while the wedding or the ending is on (Maria is him),
 * while dancing (left_out, partner_picture), and while married (the wife's
 * slot) */
static void dressed(uint8_t *ram, uint32_t at)
{
  if (s_prev_picture && s_prev_picture != dressed) s_prev_picture(ram, at);
  if (left_out(at) || partner_picture(at) || husband_away(at) || ann_store_picture(at) || husband_elsewhere(at) || wedding_ann(at) || ending_people(at)) return;
  if (married_to_him() && wife_slot(at)) {          /* the wife the game places is him */
    int to = wife_picture(&kSuitors[husband()], slot16(at, SLOT_SPRITE));
    if (to < 0) { ensure_shown(at); return; }        /* his already: and the object showing it (not hers, refused once) */
    set16(at, SLOT_SPRITE, to);
    g_ram[at + SLOT_ANIMATION] &= (uint8_t)~0x0E;    /* his own colours, not hers */
    g_ram[at + SLOT_FLAGS] |= 0x04;
    return;
  }
  int who = s_wedding != NO_WEDDING ? (g_hm_suitor_wed & WED_WHO) - 1 : s_lent_for_ending ? husband() : -1;
  if (who < 0 || who >= HM_SUITORS) return;
  const Suitor *s = &kSuitors[who];
  int sprite = slot16(at, SLOT_SPRITE), to = -1;
  /* the bride's: standing, walking (animated), then turned to the groom (two side poses) */
  if (sprite >= BRIDE_SPRITES && sprite < BRIDE_SPRITES + 4) to = sprite == BRIDE_SPRITES ? s->front : sprite == BRIDE_SPRITES + 1 ? s->front + 1 : s->side;
  else if (s_lent_for_ending && (to = wife_picture(s, sprite)) >= 0) ending_him(at);   /* the wife of the ending's scenes */
  if (to < 0) {                                      /* his already: and the object showing it (a change refused once stays refused) */
    if (sprite >= s->sprite_from && sprite <= s->sprite_to &&
        ((s_wedding == WEDDING_ON && at == SLOT_AT(SLOT_BRIDE)) || (s_lent_for_ending && (s_ending_him & (1u << slot_number(at))))))
      ensure_shown(at);
    return;
  }
  g_ram[at + SLOT_SPRITE] = (uint8_t)to; g_ram[at + SLOT_SPRITE + 1] = (uint8_t)(to >> 8);
  g_ram[at + SLOT_ANIMATION] &= (uint8_t)~0x0E;      /* his own colours, not hers */
  g_ram[at + SLOT_FLAGS] |= 0x04;
}

/* he turns to the player: his back to one above him, his side (mirrored to
 * look right) to one beside him */
static void face_player(int who, int slot)
{
  const Suitor *s = &kSuitors[who];
  uint32_t at = SLOT_AT(slot);
  int dx = hm_rd16(g_ram, HM_PLAYER_X) - slot16(at, SLOT_X), dy = hm_rd16(g_ram, HM_PLAYER_Y) - slot16(at, SLOT_Y);
  if (abs(dx) > abs(dy)) show(slot, s->side, dx > 0);
  else show(slot, dy < 0 ? s->back : s->front, false);
}

/* ── The player's A ───────────────────────────────────────────────────── */
/* The A given to the game for one of the men it brings: his line heard only
 * if the game's own box opens within a few frames (the game finds who is
 * in front of the player its own way); if not, the next A is the game's
 * again. */
enum { GAME_TURN_FRAMES = 12 };
static struct { int who, frames; } s_game_turn = { -1, 0 };
static void game_turn_tick(void)
{
  if (s_game_turn.who < 0) return;
  if (hm_rd16(g_ram, HM_FLAGS_5A) & 0x4000) { s_game_turn.who = -1; return; }   /* the game's box: heard */
  if (++s_game_turn.frames < GAME_TURN_FRAMES) return;
  g_hm_suitor[s_game_turn.who] &= (uint16_t)~GAME_HEARD;
  s_game_turn.who = -1;
}
/* Ann in front of the player, married to her father: her word of the day
 * (kAnn). On the town's own days the game's line first (its scenes count
 * the talks), ours with the next A; with something in the hands, the game's
 * (a gift). True: said. */
static int s_ann_day = -1, s_ann_heard_day = -1;
static bool ann_talk(int *slot)
{
  if (husband() != 2 || a_wife() || (hm_rd16(g_ram, HM_GAME_STATE) & 0x0002)) return false;
  if (s_ann_day == today()) return false;            /* said today: hers from now on */
  int fx, fy;
  player_ahead(&fx, &fy);
  for (int n = 0; n < SLOT_COUNT; n++) {
    uint32_t at = SLOT_AT(n);
    int sprite = slot16(at, SLOT_SPRITE);
    if (!g_ram[at] || ours(at) || sprite < ANN_FROM || sprite > ANN_TO) continue;
    int dx = slot16(at, SLOT_X) - fx, dy = slot16(at, SLOT_Y) - fy;   /* (across the counter: too far, the store's own) */
    if (dx < -12 || dx > 12 || dy < -12 || dy > 12) continue;
    if (town_day() && s_ann_heard_day != today()) { s_ann_heard_day = today(); return false; }   /* the game's first */
    s_ann_day = today();
    *slot = n;
    say(date_is(WINTER, 10) ? kAnnThanks[children()] : date_is(AUTUMN, 20) ? kAnnEggs[children()] :
        town_day() ? kAnnFest[children()][today() & 1] : kAnn[children()][today() & 1]);
    return true;
  }
  return false;
}
uint16_t suitors_pad(uint16_t pad)
{
  if (player_held()) return 0;                       /* someone is coming: the player waits (as the game holds him) */
  if (s_lent_for_ending) return pad;                 /* the ending: the game's scenes, nobody to talk to */
  static uint16_t prev;
  static bool hold;
  bool pressed = (pad & B_A) && !(prev & B_A);
  prev = pad;
  if (hold) { if (pad & B_A) return (uint16_t)(pad & ~B_A); hold = false; }
  if (!pressed || !g_cfg.male_suitors || !player_free(true)) return pad;
  if (today() == 1) return pad;                      /* the first day: the shipper's own lesson, as the game has it */
  int slot = -1;
  if (event_talk()) { hold = true; return (uint16_t)(pad & ~B_A); }
  if (ann_talk(&slot)) { hold = true; return (uint16_t)(pad & ~B_A); }
  bool holding = hm_rd16(g_ram, HM_GAME_STATE) & 0x0002;
  int who = suitor_in_front(&slot, holding && g_ram[HM_ITEM_ON_HAND]);
  if (who < 0) return pad;
  /* On the town's own days, one the game brings answers the game's way
   * first: its scenes may wait for that talk (at the festivals the game
   * marks each one talked to, $7F1F74, and the mayor's wife waits for them
   * all before she moves aside; the Star Night's places end once everybody
   * there was talked to). The next A is ours; after "pick your partner",
   * the choice is ours at once. (Not the wife's slot: her scripts are the
   * game's wife's, dressed as him.) */
  uint32_t at = SLOT_AT(slot);
  if (!ours(at) && !(married_to_him() && wife_slot(at)) && town_day() && !holding && !partner_time() &&
      !(g_hm_suitor[who] & GAME_HEARD)) {
    g_hm_suitor[who] |= GAME_HEARD;
    s_game_turn.who = who; s_game_turn.frames = 0;   /* heard, if the game's box opens (game_turn_tick) */
    return pad;
  }
  face_player(who, slot);                            /* as the town's people do: he turns to whoever talks to him */
  uint8_t it = g_ram[HM_ITEM_ON_HAND];
  if (holding && it) give(who, it);
  else if (holding) return pad;
  else if (partner_time() && s_danced_day != today()) choose_partner(who, slot);
  else if (star_night_with(who)) star_night_talk(who);
  else if (festival_map() && !(g_hm_suitor[who] & TALKED)) {   /* the festival: his line for it */
    say(kFestival[who][g_ram[HM_MAP_ID] == HARVEST_FESTIVAL]);
    g_hm_suitor[who] |= TALKED; add_love(who, TALK_LOVE);
  }
  else if (date_is(SPRING, 1) && who != husband() && !(g_hm_suitor[who] & TALKED)) {   /* the New Year's word */
    say(kNewYear[who]);
    g_hm_suitor[who] |= TALKED; add_love(who, TALK_LOVE);
  }
  else talk(who);
  hold = true;
  return (uint16_t)(pad & ~B_A);
}

/* ── The box ──────────────────────────────────────────────────────────── */
bool suitors_dialog_wanted(void)
{
  bool b = s_want_dialog && (s_said_pages || Q.asked);
  s_want_dialog = false;
  return b;
}
static void open_pages(void)
{
  memset(&s_talk, 0, sizeof s_talk);
  s_talk.pages = s_said_pages;
  for (int p = 0; p < s_said_pages; p++)
    for (int i = 0; i < TEXTBOX_LINES; i++) {
      const char *line = s_said[p * TEXTBOX_LINES + i];
      s_talk.lines[p][i] = line[0] ? line : NULL;
    }
  textbox_talk_open(&s_talk);
}
void suitors_dialog_open(void)
{
  if (s_said_pages) open_pages();
  else if (Q.asked) { Q.open = true; Q.printer.shown = Q.printer.tick = 0; }
}
static int q_letters(void)
{
  return textbox_letters(Q.line[0]) + textbox_letters(Q.line[1]) + textbox_letters(Q.opt[0]) + textbox_letters(Q.opt[1]);
}
static int q_opt_x(int i) { return 16 + 8 * (i ? 15 : 1); }
bool suitors_dialog_update(const UiInput *in)
{
  if (Q.open) {
    if (!textbox_print(&Q.printer, q_letters(), in)) return false;
    if (in->pressed & (B_LEFT | B_RIGHT | B_UP | B_DOWN)) Q.sel ^= 1;
    if (in->back || in->rclick) Q.sel = 1;
    else if (!(in->accept || in->click)) return false;
    Q.open = Q.asked = false;
    void (*answered)(int) = Q.answered;
    memset(s_said, 0, sizeof s_said); s_said_pages = 0;
    if (answered) answered(Q.sel);                   /* what he says to it comes next */
    if (!s_said_pages) return true;
    open_pages();
    return false;
  }
  if (!textbox_talk_update(&s_talk, in)) return false;
  s_said_pages = 0; memset(s_said, 0, sizeof s_said);  /* heard */
  if (Q.asked) { Q.open = true; Q.printer.shown = Q.printer.tick = 0; return false; }
  return true;
}
void suitors_dialog_draw(uint32_t *dst, int w)
{
  if (!Q.open) { textbox_talk_draw(&s_talk, dst, w); return; }
  ui_target(dst, w, 224);
  int ox = (w - 256) / 2;
  textbox_frame(ox);
  int left = Q.printer.shown;
  for (int i = 0; i < 2; i++) textbox_line(ox, i, Q.line[i], &left);
  for (int i = 0; i < 2; i++) {
    textbox_text(ox + q_opt_x(i), 191, Q.opt[i], &left);
    if (i == Q.sel && Q.printer.shown >= q_letters()) {   /* the arrow, once all is printed */
      int ax = ox + q_opt_x(i) - 7, ay = 191 + 6;
      for (int k = 0; k < 4; k++) ui_vline(ax + k, ay + k, 7 - 2 * k, UI_RGB(0xFFFFFF));
    }
  }
}


/* ── For the pause menu ───────────────────────────────────────────────── */
int suitors_count(void) { return HM_SUITORS; }
const char *suitors_name(int who) { return kSuitors[who].name; }
bool suitors_taken(void) { return g_cfg.male_suitors && (g_hm_suitor_wed & (WED_ENGAGED | WED_MARRIED)); }
int suitors_love(int who) { return love(who); }
uint32_t suitors_face(int who) { return kSuitors[who].face; }
bool suitors_is_husband(int who) { return who == husband(); }

/* At the wedding, his own people among the guests (the game's are the
 * town's, Maria's family's): Eve for her fan, his two brothers for the
 * carpenter, each shipper the other; Ann's father is one of the game's
 * guests, so for his own wedding that place is Ann's. Pictures of ours in
 * the festival guests' slots (free in the scene), on each side of the path
 * the couple walks down, turned to it, stepping in place (their side walk)
 * as the game's guests do. */
enum { EVE_SIDE = 0x248 };
static const int kWeddingGuests[HM_SUITORS][2] = {   /* their side pictures (looking left), stepping in place as the game's guests do */
  { EVE_SIDE + 1, 0 }, { 0x25F, 0x25F }, { 0, 0 }, { 0x27B, 0 }, { 0x275, 0 },
};
/* on the right of the path looking left at it; on the left, looking right */
static const int kWeddingSpots[2][3] = { { 432, 224, 0 }, { 312, 172, 1 } };
static bool s_guests_there;
static void wedding_guests(void)
{
  int who = (g_hm_suitor_wed & WED_WHO) - 1, map = g_ram[HM_MAP_ID];
  bool on = s_wedding == WEDDING_ON && map >= 4 && map <= 7 && who >= 0 && who < HM_SUITORS;
  if (!on) {                                         /* the scene over: they go (only then: the slots are others' too) */
    if (s_guests_there) for (int k = 0; k < 2; k++) take_away(GUEST_SLOT + k);
    s_guests_there = false;
    return;
  }
  s_guests_there = true;
  for (int k = 0; k < 2; k++) {
    int n = GUEST_SLOT + k;
    uint32_t at = SLOT_AT(n);
    if (!kWeddingGuests[who][k]) { take_away(n); continue; }
    if (!ours(at)) {
      if (g_ram[at]) continue;
      put(n, kWeddingGuests[who][k], kWeddingSpots[k][2], kWeddingSpots[k][0], kWeddingSpots[k][1]);
      continue;
    }
    ensure_shown(at);                                /* (made with it; shown, should a change come) */
  }
}
/* (from the picture hook) Ann's father among the guests of his own wedding: Ann */
static bool wedding_ann(uint32_t at)
{
  if (s_wedding != WEDDING_ON || (g_hm_suitor_wed & WED_WHO) != 3 || at == SLOT_AT(SLOT_BRIDE)) return false;
  int sprite = slot16(at, SLOT_SPRITE);
  if (sprite >= ANN_FROM && sprite <= ANN_TO && !ours(at)) { ensure_shown(at); return false; }
  if (sprite < DAD_FROM || sprite > DAD_TO) return false;
  set16(at, SLOT_SPRITE, ann_picture(sprite));
  g_ram[at + SLOT_FLAGS] |= 0x04;
  return true;
}

/* At the wedding, his clothes white: the groom's suit. His body's piece
 * (the lower one of his front picture) is drawn with a palette of its own,
 * OBJ palette 7 (none of the scene's people use it): the townsfolk's (4),
 * his clothes' colours made white, darker shades a light grey; his head's
 * piece keeps the townsfolk's. Set in the picture chip's object list and
 * colours after the game made them, every frame of the scene (as goddess.c
 * lifts the bride). */
enum { SUIT_PALETTE = 7, TOWNSFOLK_PALETTE = 4, TOWNSFOLK_COLOURS = 0x14DE80 };
static const uint16_t kSuit[HM_SUITORS] = {             /* the colours of his clothes, a bit each */
  1 << 1 | 1 << 2 | 1 << 3 | 1 << 6 | 1 << 7,          /* the light suit, the trousers */
  1 << 5 | 1 << 6 | 1 << 7,                            /* the blue jacket and trousers, the shirt */
  1 << 3 | 1 << 5 | 1 << 6 | 1 << 12,                  /* the overalls, the shirt, the trousers, the shoes */
  1 << 5 | 1 << 6 | 1 << 7 | 1 << 8,                   /* the trousers, the vest, the shirt */
  1 << 5 | 1 << 6 | 1 << 7,                            /* the trousers, the shirt */
};
/* A colour of his clothes that is also his chin's (the top rows of the body's
 * piece): there, in the piece's graphics as loaded, it is made an unused one
 * of the palette, which keeps the colour (Ann's father's shirt, the shipper's
 * vest are their chins' shade). {the colour, the unused one, the rows, the
 * skin's colour}; 0: none. In the first three rows (the jaw) always; below,
 * down to the given row, only next to his skin (Ann's father's neck: its
 * shade stays, his shirt's collar around it goes white with the suit). */
enum { JAW_ROWS = 3 };
static const uint8_t kChin[HM_SUITORS][4] = { { 0 }, { 0 }, { 12, 4, 4, 11 }, { 8, 4, 3, 0 }, { 0 } };
static void chin_kept(uint16_t attr, const uint8_t chin[4])
{
  int tile = attr & 0xFF, name = (attr >> 8) & 1;
  uint32_t base = name ? PPU_objTileAdr2(g_ppu) : PPU_objTileAdr1(g_ppu);
  uint32_t a[2];
  for (int t = 0; t < 2; t++)                        /* the two tiles of the piece's top row */
    a[t] = (base + (uint32_t)((tile & 0xF0) | ((tile + t) & 0x0F)) * 16) & 0x7FFF;
  for (int y = 0; y < chin[2]; y++) {
    int px[16];
    for (int t = 0; t < 2; t++) {
      uint16_t lo = g_ppu->vram[(a[t] + y) & 0x7FFF], hi = g_ppu->vram[(a[t] + 8 + y) & 0x7FFF];
      for (int x = 0; x < 8; x++) {
        int b = 7 - x;
        px[8 * t + x] = (lo >> b & 1) | (lo >> (8 + b) & 1) << 1 | (hi >> b & 1) << 2 | (hi >> (8 + b) & 1) << 3;
      }
    }
    for (int x = 0; x < 16; x++) {
      if (px[x] != chin[0]) continue;
      bool by_skin = chin[3] && ((x > 0 && px[x - 1] == chin[3]) || (x < 15 && px[x + 1] == chin[3]));
      if (y >= JAW_ROWS && !by_skin) continue;
      int t = x / 8, b = 7 - x % 8, to = chin[1];
      uint16_t lo = g_ppu->vram[(a[t] + y) & 0x7FFF], hi = g_ppu->vram[(a[t] + 8 + y) & 0x7FFF];
      uint16_t m0 = (uint16_t)(1u << b), m1 = (uint16_t)(1u << (8 + b));
      lo = (uint16_t)((lo & ~(m0 | m1)) | ((to & 1) ? m0 : 0) | ((to & 2) ? m1 : 0));
      hi = (uint16_t)((hi & ~(m0 | m1)) | ((to & 4) ? m0 : 0) | ((to & 8) ? m1 : 0));
      g_ppu->vram[(a[t] + y) & 0x7FFF] = lo; g_ppu->vram[(a[t] + 8 + y) & 0x7FFF] = hi;
    }
  }
}
static int sprite_pieces(int sprite, int dy[4])       /* the game's tables (src/objects.c): the pieces' offsets down */
{
  uint32_t table = hm_rom_at(sprite >= 0x262 ? 0x878080u : 0x868080u), bank = table & 0xFF0000u;
  table += sprite >= 0x262 ? 2u * (uint32_t)(sprite - 0x262) : 2u * (uint32_t)sprite;
  uint32_t entry = bank | hm_bus_rd16(g_ram, table);
  uint32_t list = bank | hm_bus_rd16(g_ram, entry);
  int n = hm_bus_rd8(g_ram, list);
  if (n > 4) n = 4;
  for (int k = 0; k < n; k++) dy[k] = (int8_t)hm_bus_rd8(g_ram, list + 1 + 5u * (uint32_t)k + 3);
  return n;
}
static void wedding_suit(void)
{
  if (s_wedding != WEDDING_ON || !g_ppu || !g_rom) return;
  int who = (g_hm_suitor_wed & WED_WHO) - 1;
  if (who < 0 || who >= HM_SUITORS) return;
  const Suitor *s = &kSuitors[who];
  uint32_t at = SLOT_AT(SLOT_BRIDE);
  int sprite = slot16(at, SLOT_SPRITE);
  if (!g_ram[at] || !(sprite == s->front || sprite == s->front + 1 || sprite == s->side)) return;
  const uint8_t *colours = g_rom + hm_rom_file(TOWNSFOLK_COLOURS);   /* in another version, where it has them */
  for (int i = 0; i < 16; i++) {
    uint16_t c = (uint16_t)(colours[2 * i] | colours[2 * i + 1] << 8);
    if (kSuit[who] & (1u << i)) {
      int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31, l = (r * 3 + g * 6 + b) / 10;   /* 0-31 */
      int w = 25 + l * 6 / 31;                        /* white, the darker shades a very light grey */
      c = (uint16_t)(w | w << 5 | (w + 1 > 31 ? 31 : w + 1) << 10);
    }
    g_ppu->cgram[0x80 + 16 * SUIT_PALETTE + i] = c;
  }
  if (kChin[who][0])                                  /* the chin's colour, kept (see below) */
    g_ppu->cgram[0x80 + 16 * SUIT_PALETTE + kChin[who][1]] =
      (uint16_t)(colours[2 * kChin[who][0]] | colours[2 * kChin[who][0] + 1] << 8);
  int dy[4], n = sprite_pieces(sprite, dy), body = 0;
  for (int k = 1; k < n; k++) if (dy[k] > dy[body]) body = k;
  int sx = slot16(at, SLOT_X) - hm_rd16(g_ram, HM_CAMERA_X), sy = slot16(at, SLOT_Y) - hm_rd16(g_ram, HM_CAMERA_Y);
  for (int i = 0; i < 128; i++) {
    uint16_t attr = g_ppu->oam[2 * i + 1];
    int x = PpuOamX(g_ppu, i), y = PpuOamY(g_ppu, i);
    if (((attr >> 9) & 7) != TOWNSFOLK_PALETTE) continue;
    if (abs(x - (sx - 8)) > 2 || abs(y - (sy + dy[body])) > 2) continue;
    g_ppu->oam[2 * i + 1] = (uint16_t)((attr & ~(7u << 9)) | SUIT_PALETTE << 9);
    if (kChin[who][0]) chin_kept(attr, kChin[who]);
  }
}

/* ── 10. Every frame ──────────────────────────────────────────────────── */
void suitors_frame(void)
{
  static int day = -1;
  g_hm_suitors_on = g_cfg.male_suitors;              /* the diary keeps them (src/save.c) */
  if (!g_cfg.male_suitors || !hm_diary_loaded(g_ram)) { wife_stand_in(-1, 0); return; }
  if (day != today()) {                              /* a new day: nobody talked to or given anything yet */
    day = today();
    for (int i = 0; i < HM_SUITORS; i++) g_hm_suitor[i] &= (uint16_t)~(TALKED | GIFTED | DANCED | GAME_HEARD | STARRED);
  }
  /* the game's hooks, shared with the Goddess (goddess.c sets hers first, every frame) */
  if (g_hm_feather_used != feather_used) { s_prev_feather = g_hm_feather_used; g_hm_feather_used = feather_used; }
  if (g_hm_night_wife != suitors_night) { s_prev_night = g_hm_night_wife; g_hm_night_wife = suitors_night; }
  if (g_hm_map_events != suitors_map_events) { s_prev_map_events = g_hm_map_events; g_hm_map_events = suitors_map_events; }
  if (g_hm_auto_text != ending_words) { s_prev_auto_text = g_hm_auto_text; g_hm_auto_text = ending_words; }
  bool dressing = s_wedding != NO_WEDDING || s_lent_for_ending || (P.who >= 0 && P.on) || married_to_him();
  if (dressing && g_hm_slot_picture != dressed) { s_prev_picture = g_hm_slot_picture; g_hm_slot_picture = dressed; }
  if (!dressing && g_hm_slot_picture == dressed) { g_hm_slot_picture = s_prev_picture; s_prev_picture = NULL; }

  for (int n = 0; n < SLOT_COUNT; n++)               /* ours, dropped by the game a frame ago: free */
    if (ours(SLOT_AT(n)) && (g_ram[SLOT_AT(n) + SLOT_FLAGS] & 0x40)) take_away(n);

  if (s_feather_used) {
    s_feather_used = false;
    int who = suitor_in_front(NULL, true);
    if (who >= 0) propose(who);
  }
  game_turn_tick();
  event_tick();
  festival_tick();
  partner_tick();
  wedding_tick();
  house_door_tick();
  married_tick();
  adoption_tick();
  ending_tick();
  wedding_guests();
  wedding_suit();
}

/* ── Save states ────────────────────────────────────────────────────────
 * A save state is the whole machine at one moment (native/hw.c); what the
 * suitors remember of the day and of a scene going on goes with it, so a
 * state loaded in the middle of one goes on from there, and the day's
 * marks are that moment's: loaded from before a dance, he can be asked
 * again. Nothing pointing into the program is kept: the messenger's words
 * are found again from who he is, and a box of ours left open is closed.
 * A state saved before the suitors kept theirs: the day's marks are
 * forgotten, so nothing stays refused for the rest of that day. */
#define KEEP(x) i->func(i, &(x), sizeof(x))
void suitors_saveload(SaveLoadInfo *i)
{
  KEEP(E); KEEP(s_danced_day); KEEP(P); KEEP(s_holding); KEEP(s_feather_used);
  KEEP(M.x); KEEP(M.y); KEEP(M.to_y); KEEP(M.frames); KEEP(M.sprite); KEEP(M.going); KEEP(M.gone); KEEP(M.next_morning);
  KEEP(s_wedding); KEEP(s_wedding_frames); KEEP(s_lent_for_ending); KEEP(s_lent_for_night);
  KEEP(s_marias_love); KEEP(s_children_before); KEEP(s_adoption_due); KEEP(s_talk_of_child); KEEP(A);
}
#undef KEEP
void suitors_state_loaded(bool kept)
{
  W.n = 0;                                           /* the Sprites' way: found again from where they are */
  s_said_pages = 0;
  memset(s_said, 0, sizeof s_said);
  memset(&Q, 0, sizeof Q);
  s_want_dialog = false;
  s_game_turn.who = -1;
  s_guests_there = s_wedding == WEDDING_ON;          /* the wedding's guests out only during it */
  if (kept) {
    M.words = E.who < 0 ? NULL : M.next_morning ? kSuitors[E.who].event.next_day : kSuitors[E.who].event.call;
    return;
  }
  s_danced_day = -1;
  P.who = -1; P.asked = P.on = false;
  s_lent_for_ending = false;                         /* found again by its RAM (ending_tick) */
}

void suitors_reset(void)
{
  /* the diary loaded next brings their love back (src/save.c) */
  s_said_pages = 0;
  memset(s_said, 0, sizeof s_said);
  memset(&Q, 0, sizeof Q);
  s_want_dialog = false;
  E.state = EV_NONE; E.who = -1; E.day = -1; E.next_day_said = -1; E.end_day = false;
  s_danced_day = -1;
  P.who = -1; P.asked = P.on = false;
  s_wedding = NO_WEDDING;
  s_lent_for_ending = false; s_guests_there = false;
  s_adoption_due = false;
  memset(&A, 0, sizeof A);
  s_game_turn.who = -1;
  if (g_hm_slot_picture == dressed) g_hm_slot_picture = s_prev_picture;
}
