/* guide_texts.c: the guide's own texts (guide_texts.h). */
#include "pause/guide_texts.h"

/* ---- the story ---- */

const GuideStep guide_steps_balance[] = {
    { FLAG_ALWAYS, FLAG_NEVER, {
        { "The mines of Narshe", "ナルシェの たんこう" },
        { "What the Empire is after lies deep in the mines, to the north.",
          "ていこくの もとめるものは きたの たんこうの おくに あります" },
        { "Go north through the town and on into the mines. Whelk guards the way: strike its head, and wait while it "
            "is "
          "in its shell, or it answers with lightning.",
          "まちを きたへ ぬけて たんこうへ\nユミールは あたまを ねらいます からに はいったら まちます" } } },
    { 0x001, FLAG_NEVER, {
        { "Out of Narshe", "ナルシェから にげる" },
        { "The front door is watched. South of the mountains lies a castle in the desert.",
          "おもてには みはりが います\nやまの みなみの さばくに しろが あります" },
        { "Leave by the back door, cross the bridge and enter the mines. With the moogles' help keep the guards away "
          "from Terra and beat their leader. The way out is a switch on the cave's wall. Then walk south to Figaro "
          "Castle.",
          "うらぐちから はしを わたり たんこうへ\nモーグリたちと ティナを まもり リーダーを たおします\n"
          "かべの スイッチで そとへ でて みなみの フィガロじょうへ" } } },
    { 0x004, FLAG_NEVER, {
        { "The king of Figaro", "フィガロの おう" },
        { "The king would like to be seen again, and so would the castle.",
          "おうは もういちど あいたいようです しろも みてまわりましょう" },
        { "Speak with Edgar on his throne, look about in the castle, in the east tower too, and speak with him again. "
          "When Kefka comes, stay close to Edgar.",
          "エドガーと はなし しろを まわって もういちど はなします" } } },
    { 0x006, FLAG_NEVER, {
        { "Over the mountains", "やまを こえて" },
        { "The Returners hide beyond the mountains in the east. A cave leads to the town before them.",
          "リターナーは ひがしの やまの むこうです\nてまえの まちへは どうくつを とおります" },
        { "Go through the cave south-east of the desert to South Figaro, buy what you need, and go north to Mt. Kolts. "
          "Vargas waits near its far side: when Sabin comes, use his Blitz Pummel: Left, Right, Left, then confirm.",
          "さばくの なんとうの どうくつから サウスフィガロへ それから きたの コルツやまへ\n"
          "バルガスには マッシュの ひっさつわざ ばくれつけん ひだり みぎ ひだり けってい" } } },
    { 0x010, FLAG_NEVER, {
        { "The Returners", "リターナー" },
        { "Their hideout lies north of Mt. Kolts.", "ほんきょちは コルツやまの きたです" },
        { "Walk north from the mountain to the hideout and meet Banon. He will ask Terra for something: Tips has what "
          "each answer brings.",
          "やまから きたへ あるき バナンに あいます\nバナンの たのみは コツの ページに あります" } } },
    { 0x016, FLAG_NEVER, {
        { "Down the river", "かわを くだる" },
        { "There is a raft behind the hideout.", "ほんきょちの うらに いかだが あります" },
        { "Speak with everyone, then take the raft. Banon must not fall: his Health heals all and costs nothing. "
          "Ultros fears fire.",
          "みんなと はなして いかだに のります\nバナンが たおれては いけません いのりで かいふくします\n"
          "オルトロスは ほのおに よわいです" } } },
    { 0x046, FLAG_NEVER, {
        { "Where Terra went", "ティナの ゆくえ" },
        { "She flew west, beyond the desert. Figaro Castle can dig its way there.",
          "ティナは さばくの にしへ とびました\nフィガロじょうは すなに もぐれます" },
        { "Have the castle's engineer take you to Kohlingen. Go south to Jidoor, then north to Zozo, and climb the "
          "tallest building there. Dadaluma waits at its top. The clock is in Tips.",
          "しろの きかんしつの おとこに たのんで コーリンゲンへ\nジドールから きたの ゾゾへ いき いちばん たかい "
          "たてものを のぼります\nとけいは コツの ページに あります" } } },
    { 0x053, FLAG_NEVER, {
        { "A way to the Empire", "ていこくへの みち" },
        { "Only an airship can reach it. Its owner is a gambler who loves the opera, and one singer above all.",
          "ていこくへは ひくうていしか ありません\nもちぬしは オペラの かしゅに むちゅうです" },
        { "In Jidoor speak with the impresario and read his letter, then go south to the Opera House. Celes' lines are "
          "in Tips. When Ultros is above the stage: the man in the room far right, his far right switch, then the "
          "room far left and up.",
          "ジドールで だんちょうと はなし てがみを よみ みなみの オペラざへ\nかしは コツの ページに あります\n"
          "オルトロスが でたら みぎはしの へやの おとこと はなし いちばん みぎの スイッチ それから "
          "ひだりはしの へやから うえへ" } } },
    { 0x05E, FLAG_NEVER, {
        { "The Magitek factory", "まどうこうじょう" },
        { "Vector lies in the middle of the southern land. Somebody there is no friend of the Empire.",
          "ベクタは みなみの たいりくの まんなかです\nていこくを きらう ひとが います" },
        { "Speak with the old man by the crates in Vector: he helps you past the guard. Inside, ride the belts and "
          "the hook down. Ifrit and Shiva stop when they have fought enough. Number 024 keeps changing what it is "
          "weak to.",
          "ベクタの はこの そばの ろうじんが みはりを どうにか してくれます\nベルトと フックで したへ\n"
          "イフリートと シヴァは しばらく たたかうと やめます\n024は じゃくてんを かえます" } } },
    { 0x068, FLAG_NEVER, {
        { "Back to Zozo", "ゾゾへ もどる" },
        { "What was found in the factory may wake Terra.",
          "こうじょうで みつけたものが ティナを めざめさせる かもしれません" },
        { "Take the mine car out, beating Number 128, and meet Setzer in the town. The two cranes come next: each is "
          "healed by one element and weak to another. Then fly to Zozo and go to Terra.",
          "トロッコで にげて ナンバー128を たおし まちへ\nクレーンは ひとつずつ たおします\n"
          "それから ゾゾの ティナの ところへ とびます" } } },
    { 0x070, FLAG_NEVER, {
        { "The sealed gate", "ふういんの もん" },
        { "The Returners are in Narshe. What they want lies behind an Imperial base in the east.",
          "リターナーは ナルシェに います\nもくてきちは ひがしの ていこくの きちの おくです" },
        { "Fly to Narshe and speak with Banon. Then take Terra to the base east of Vector, which stands empty, and "
          "through the cave behind it to the gate.",
          "ナルシェで バナンと はなします\nそれから ティナを つれて ベクタの ひがしの きちを とおり どうくつの "
          "おくへ" } } },
    { 0x079, FLAG_NEVER, {
        { "Dinner in Vector", "ベクタの ばんさん" },
        { "The airship goes no further. The Emperor asks you to his table.",
          "ひくうていが おちました\nこうていが しょくじに まねいています" },
        { "Walk to Vector and into the palace. Before dinner speak with as many soldiers as you can while the time "
          "runs, and at the table answer kindly and without pride: the more they like you, the more the Empire gives.",
          "ベクタの きゅうでんへ\nじかんの うちに できるだけ おおくの へいしと はなします\n"
          "しょくじでは れいぎただしく こたえると おくりものが ふえます" } } },
    { 0x07D, FLAG_NEVER, {
        { "A ship for the north", "きたへの ふね" },
        { "The General waits where ships leave.", "しょうぐんは みなとで まっています" },
        { "Go to Albrook, south of Vector, and speak with Leo at the docks. Sleep at the inn, then board the ship.",
          "ベクタの みなみの アルブルグの みなとで レオと はなします\nやどやで やすんでから ふねへ" } } },
    { 0x089, FLAG_NEVER, {
        { "The village of Thamasa", "サマサの むら" },
        { "The people of this village have something to hide.", "この むらの ひとは なにかを かくしています" },
        { "Speak with Strago in his house, then sleep at the inn. When a house burns go in after Relm. FlameEater is "
          "weak to ice.",
          "ストラゴスと はなし やどやに とまります\nかじの いえに リルムを たすけに いきます\n"
          "フレイムイーターは れいきに よわいです" } } },
    { 0x091, FLAG_NEVER, {
        { "The espers' mountain", "げんじゅうの やま" },
        { "The espers have gone to where they feel power. It is west of the village.",
          "げんじゅうは ちからを かんじる ばしょへ むかいました むらの にしです" },
        { "Enter the mountain west of Thamasa and look at the three statues. Ultros is there again. Go on through the "
          "caves to the espers.",
          "サマサの にしの やまで 3つの ぞうを しらべます\nオルトロスを たおして おくへ" } } },
    { 0x099, FLAG_NEVER, {
        { "Peace in Thamasa", "サマサの わへい" },
        { "The General should meet the espers.", "しょうぐんと げんじゅうを あわせましょう" },
        { "Go back to Thamasa with the espers. When the fighting is over the airship comes for you.",
          "げんじゅうと いっしょに サマサへ もどります\nたたかいの あと ひくうていが きます" } } },
    { 0x09C, FLAG_NEVER, {
        { "The Floating Continent", "またいりく" },
        { "Look up: a land has risen into the sky.", "そらを みてください たいりくが うかんでいます" },
        { "Buy what you need first. On deck choose to fly there with a party of three. The Air Force comes, with "
          "Ultros and Chupon in between.",
          "さきに かいものを します\nかんぱんから 3にんで むかいます\nくうぐんと オルトロスが きます" } } },
    { 0x0A0, FLAG_NEVER, {
        { "To the three statues", "3つの ぞうへ" },
        { "The Emperor stands at the middle of it all. Somebody you know lies where you landed.",
          "こうていは まんなかに います\nおりた ところに しっている ひとが たおれています" },
        { "Take Shadow along. The ground changes as you step on it. AtmaWeapon guards the way: save "
          "before it. It falls too when its MP is gone.",
          "シャドウを つれて いきます\nじめんは あるくと かわります\n"
          "アルテマウェポンの まえで セーブします MPが なくなっても たおれます" } } },
    { 0x0AD, FLAG_NEVER, {
        { "Off the continent", "またいりくから にげる" },
        { "There are six minutes, and one of you is still missing.",
          "のこりは 6ぷんです ひとり たりません" },
        { "Run back to the edge above the airship. Do not jump at once: wait there for Shadow. He comes when five "
          "seconds are left.",
          "ひくうていの うえの はしまで はしります\nすぐに とばず シャドウを まちます\n"
          "のこり 5びょうで きます" } } }
};
const unsigned guide_steps_balance_count = COUNT(guide_steps_balance);

const GuideStep guide_steps_ruin[] = {
    { 0x0A4, FLAG_NEVER, {
        { "Cid is hungry", "シドの ごはん" },
        { "There are fish at the beach. They are not all alike.",
          "はまべに さかなが います どれも おなじでは ありません" },
        { "Catch the quick fish and leave the slow ones, which do him harm. Bring them one after the other until he "
          "is well. The story goes on either way.",
          "はやい さかなを とります おそい さかなは からだに わるいです\nげんきに なるまで はこびます\n"
          "どちらに なっても はなしは すすみます" } } },
    { 0x0B2, 0x0B3, {
        { "Off the island", "しまを でる" },
        { "Beside the stove there is a way down. After the sea, follow the coast to the towns.",
          "だんろの そばに かいだんが あります\nうみを わたったら まちを たずねます" },
        { "Take the raft below the house. From Albrook go north to Tzen, where Sabin holds up a house, then round to "
          "Mobliz and on west to Nikeah.",
          "いえの したの いかだで でます\nアルブルグから きたの ツェンに マッシュが います\n"
          "それから モブリズを とおり ニケアへ" } } },
    { 0x0AB, FLAG_NEVER, {
        { "The man named Gerad", "ジェフという おとこ" },
        { "He looks like someone. He is on his way to a castle that lies under the sand.",
          "だれかに にています\nすなの なかの しろへ むかっています" },
        { "Take the ship to South Figaro and follow him into the cave, over the turtle's back and into the castle. "
          "The Tentacles hold it fast below.",
          "ふねで サウスフィガロへ いき どうくつを ついていきます\nかめに のって しろの なかへ\n"
          "したで しょくしゅが しろを とめています" } } },
    { 0x0C6, 0x0C7, {
        { "A pilot without a ship", "ふねの ない パイロット" },
        { "Figaro Castle moves again. Someone sits in a pub in the north-west.",
          "フィガロじょうが また うごきます\nほくせいの さかばに だれか います" },
        { "Have the castle take you to Kohlingen and speak with Setzer in the pub.",
          "しろで コーリンゲンへ いき さかばの セッツァーと はなします" } } },
    { 0x0CA, FLAG_NEVER, {
        { "Darill's Tomb", "ダリルの はか" },
        { "Setzer knows of another airship. It rests with its owner, west of Kohlingen.",
          "もう 1せきの ひくうていは もちぬしと ねむっています コーリンゲンの にしです" },
        { "Go through the tomb. Two switches change the water's height, and a turtle carries you over. Dullahan "
          "guards the end, and is weak to fire. The writing on the stones is in Tips.",
          "はかの おくへ すすみます\nスイッチで みずの たかさが かわり かめが はこびます\n"
          "デュラハンは ほのおに よわいです\nいしの もじは コツの ページに あります" } } },
    { 0x0CC, FLAG_NEVER, {
        { "The last tower", "さいごの とう" },
        { "It stands where Vector was. Three parties are needed, and the world is still full of friends.",
          "ベクタの あとに たっています\nパーティが 3つ いります なかまを さがしましょう" },
        { "Friends, Espers and Dragons say what is still to be found. When twelve or more are ready, fly to the "
          "tower and drop in with three parties. Give each a healer: they open the way for one another.",
          "なかま げんじゅう りゅうの ページを みてください\nじゅんびが できたら 3つの パーティで とうへ\n"
          "パーティは たがいに みちを ひらきます それぞれに かいふくやくを" } } }
};
const unsigned guide_steps_ruin_count = COUNT(guide_steps_ruin);

const GuideStep guide_scenarios[GUIDE_SCENARIOS] = {
    { 0x021, FLAG_NEVER, {
        { "Terra, Edgar and Banon", "ティナ エドガー バナン" },
        { "Narshe's gate is shut to them, but Terra has left the town before.",
          "ナルシェの もんは しまっています\nティナは べつの みちを しっています" },
        { "Ride the raft on to Narshe and use the hidden way in the cliff west of the gate. In the cave of lights "
          "walk just as the light has walked. Then go to Arvis' house.",
          "いかだで ナルシェへ もんの にしの がけに かくしつうろが あります\n"
          "ひかりの とおった みちを そのまま あるきます\nそれから ジュンの いえへ" } } },
    { 0x01E, FLAG_NEVER, {
        { "Locke", "ロック" },
        { "The town is full of soldiers. A merchant's clothes would help, and so would a word.",
          "まちは へいしで いっぱいです\nしょうにんの ふくと あいことばが いります" },
        { "Steal a merchant's clothes and his cider and bring the cider to the old man: the boy on his stairs lets you "
          "by for the word Courage. Below, free Celes and take the key from the sleeping guard: it winds the clock. "
              "Celes' "
          "Runic takes TunnelArmr's magic away.",
          "しょうにんの ふくと さけを ぬすみ さけを ろうじんに とどけます\nかいだんの こどもに ゆうきと いって ちかへ\nセリスを たすけ ねている "
          "へいしの かぎで とけいの ねじを まきます\nディッグアーマーの まほうは セリスの まふうけんで" } } },
    { 0x044, FLAG_NEVER, {
        { "Sabin", "マッシュ" },
        { "An Imperial camp, a forest full of ghosts and a wild plain lie before him.",
          "ていこくの じんち まよいの もり けものの へいげんを とおります" },
        { "From the house go south to the camp, then into the forest. On the train shut the first and third valve and "
          "throw the switch. A Fenix Down hurts the Phantom Train. On the Veldt give Gau Dried Meat from Mobliz, then "
          "dive at Crescent Mountain and go to Nikeah.",
          "じんちから もりへ れっしゃでは 1ばんと 3ばんの べんを しめて スイッチ\n"
          "まれっしゃには フェニックスのおが ききます\nガウに モブリズの ほしにくを あげて みかづきのやまから "
          "うみへ ニケアに つきます" } } }
};

/* ---- friends ---- */

enum { TERRA, LOCKE, CYAN, SHADOW, EDGAR, SABIN, CELES, STRAGO, RELM, SETZER, MOG, GAU, GOGO, UMARO };

const GuideFriend guide_friends[] = {
    { SHADOW, false, {
        { "Shadow", "シャドウ" },
        { "He goes with whoever pays, and leaves when he likes.", "かねで うごき すきなときに さります" },
        { "He sits in pubs, in Kohlingen above all, and asks 3000 GP. He may leave after any battle. You need not have "
          "him: he comes into the story by himself.",
          "コーリンゲンなどの さかばに います 3000ギルです\nたたかいの あとに さることも あります" } } },
    { GAU, false, {
        { "Gau", "ガウ" },
        { "A wild boy lives on the Veldt, and he is hungry.", "けものがはらの しょうねんは おなかが すいています" },
        { "Give him Dried Meat when he appears after a battle on the Veldt. After he Leaps there, win battles with a "
          "place free in the party until he is back.",
          "けものがはらの たたかいの あとに ほしにくを あげます\nとびこんだら パーティを ひとり あけて "
          "たたかい もどるのを まちます" } } },
    { MOG, false, {
        { "Mog", "モグ" },
        { "In Narshe a thief is about. What he drops is worth less than whom he holds.",
          "ナルシェに どろぼうが います\nたからより だいじな ものが あります" },
        { "With the airship, after Terra is back, a wolf breaks into Narshe's treasure house. Follow him up the "
          "cliffs. Help the moogle and Mog joins you; take the treasure and it is a Gold Hairpin. Mog can still be "
          "found later.",
          "ティナが もどったら ナルシェの どろぼうを がけの うえまで おいます\nモーグリを たすければ なかまに "
          "たからを とれば きんのかみかざり\nモグは あとでも なかまに できます" } } },

    { SABIN, true, {
        { "Sabin", "マッシュ" },
        { "A house is falling down in Tzen, and somebody holds it up.",
          "ツェンの くずれる いえを だれかが ささえています" },
        { "Go into the house and bring the child out before the time is up.", "じかんの うちに いえの なかの こどもを たすけます" } } },
    { EDGAR, true, {
        { "Edgar", "エドガー" },
        { "In Nikeah a man leads a band of thieves. He says he does not know you.",
          "ニケアで とうぞくを つれた おとこが しらないふりを します" },
        { "Speak with Gerad in Nikeah, cross by ship and follow him through the cave to Figaro Castle.",
          "ニケアで ジェフと はなし ふねと どうくつを ついて フィガロじょうへ" } } },
    { SETZER, true, {
        { "Setzer", "セッツァー" },
        { "He has lost his ship, and drinks.", "ふねを うしない さけを のんでいます" },
        { "He is in the pub of Kohlingen. Figaro Castle takes you there.", "コーリンゲンの さかばに います フィガロじょうで いけます" } } },
    { TERRA, true, {
        { "Terra", "ティナ" },
        { "She looks after the children of a ruined village.", "こわれた むらで こどもたちを まもっています" },
        { "Go to Mobliz and fight Phunbaba; she will not come yet. Come back later, find her below the house and fight "
          "him again.",
          "モブリズで フンババと たたかいます まだ なかまには なりません\nあとで もういちど いき また たたかいます" } } },
    { CYAN, true, {
        { "Cyan", "カイエン" },
        { "In Maranda a girl gets letters from a man who cannot have written them.",
          "マランダの むすめに かけるはずのない ひとから てがみが きます" },
        { "Read the letters of Lola in Maranda and send her answer. Then in Zozo buy Rust-Rid for 1000 GP, open the "
          "rusted door by way of the cafe and climb Mt. Zozo.",
          "マランダの ローラの てがみを よみ へんじを だします\nゾゾで さびとりを 1000ギルで かい さびた とびらから "
          "ゾゾさんを のぼります" } } },
    { GAU, true, {
        { "Gau", "ガウ" },
        { "He went home to become stronger.", "つよく なるため うちへ かえりました" },
        { "Fight on the Veldt with a place free in the party until he comes.",
          "けものがはらで パーティを ひとり あけて たたかいます" } } },
    { SHADOW, true, {
        { "Shadow", "シャドウ" },
        { "If he left the Floating Continent with you he lies in a cave on the Veldt.",
          "またいりくを いっしょに でたなら けものがはらの どうくつに います" },
        { "Bring him from the cave to Thamasa. Later bet the Striker, found in that cave, at the colosseum and beat "
          "him there. If you did not wait for him, Relm is in the cave and he is gone.",
          "どうくつから サマサへ はこびます\nあとで とうぎじょうで どうくつの いちげきのやいばを かけて たたかいます\n"
          "またなかったなら どうくつには リルムが います" } } },
    { MOG, true, {
        { "Mog", "モグ" },
        { "One moogle is left in Narshe.", "ナルシェに モーグリが ひとり います" },
        { "Go through the mines to the cave where the moogles lived. Then search the wall where he stood: his Moogle "
          "Charm keeps battles away.",
          "たんこうの モーグリの どうくつに います\nたっていた ばしょの かべを しらべると モルルのおまもりが "
          "あります" } } },
    { UMARO, true, {
        { "Someone in the snow", "ゆきの なかの だれか" },
        { "In Narshe they speak of footprints. He listens to nobody but Mog.",
          "ナルシェに おおきな あしあとが あります モグの いうことだけ ききます" },
        { "Take Mog along. Beat Tritoch on the cliff and jump into the hole behind. At the end of the cave touch the "
          "bone carving and win: Mog talks him round.",
          "モグを つれて いきます\nがけの ヴァリガルマンダを たおし うしろの あなへ とびこみます\n"
          "おくの ほねの ちょうこくを しらべ たたかいに かちます" } } },
    { RELM, true, {
        { "Relm", "リルム" },
        { "A rich man in Jidoor has a painter, and a picture nobody can finish.",
          "ジドールの ふごうが えかきを やといましたが えが できあがりません" },
        { "Light the lamp in Owzer's house, go down past the pictures and beat Chadarnook: strike only when the demon "
          "shows, not the lady.",
          "アウザーの いえの あかりを つけ ちかへ\nチャダルヌークは あくまの ときだけ こうげきします" } } },
    { STRAGO, true, {
        { "Strago", "ストラゴス" },
        { "He walks in circles with those who worship a tower.", "とうを あがめる ひとたちと あるいています" },
        { "Take Relm to the Fanatics' Tower and let her speak with him.", "リルムを つれて きょうしんしゃのとうへ いきます" } } },
    { LOCKE, true, {
        { "Locke", "ロック" },
        { "He looks for something that brings back the dead.", "しんだ ひとを よみがえらせる ひほうを さがしています" },
        { "Land by the ring of mountains at the Phoenix Cave and go in with two parties, who open the way for each "
          "other. He is at the end.",
          "やまに かこまれた フェニックスのどうくつへ 2つの パーティで はいります\nおくに ロックが います" } } },
    { GOGO, true, {
        { "Someone swallowed", "のみこまれた だれか" },
        { "On the island in the north-east something eats whoever comes.",
          "ほくとうの しまの まものは なんでも のみこみます" },
        { "Fight on Triangle Island and let the Zone Eater swallow the whole party, without killing it. The one who "
          "copies all is at the end of the cave inside.",
          "さんかくじまで ゾーンイーターに ぜんいん のみこまれます たおしては いけません\n"
          "なかの どうくつの おくに います" } } }
};
const unsigned guide_friends_count = COUNT(guide_friends);

/* ---- espers ---- */

#define IN_ZOZO { "At the top of the tall building in Zozo.", "ゾゾの いちばん たかい たてものの うえ" }
#define IN_ZOZO_HOW { "Ramuh gives them when you have found Terra. Pick all four up.",                                 \
    "ティナを みつけると ラムウたちが くれます 4つ とも ひろいます" }
#define IN_TUBES { "In the Magitek factory in Vector.", "ベクタの まどうこうじょう" }
#define IN_TUBES_HOW { "Six espers are kept in glass behind Number 024. The story gives you all of them.",             \
    "024の おくに 6たいが とらえられています はなしが すすむと すべて てに はいります" }
#define AT_AUCTION { "At the auction in Jidoor.", "ジドールの オークション" }
#define AT_AUCTION_HOW { "It is not always offered. Bring much money, go out and in again until it is, and bid on.",   \
    "いつも あるとは かぎりません\nかねを ためて なんども はいりなおして せりおとします" }

const GuideEsper guide_espers[GUIDE_ESPERS] = {
    [0] = { false, IN_ZOZO, IN_ZOZO_HOW },
    [1] = { false, IN_TUBES, { "He waits with Shiva where the hook leads. Fight them until they stop.",
        "フックの したに シヴァと います\nたたかいを やめるまで たたかいます" } },
    [2] = { false, IN_TUBES, { "She waits with Ifrit where the hook leads. Fight them until they stop.",
        "フックの したに イフリートと います\nたたかいを やめるまで たたかいます" } },
    [3] = { false, IN_ZOZO, IN_ZOZO_HOW },
    [4] = { true, { "In a cave below Narshe's cliffs.", "ナルシェの がけの したの どうくつ" }, {
        "It is the eye of the bone carving in Umaro's cave. Who takes it has to fight him.",
        "ウーマロの どうくつの ほねの ちょうこくの めです とると たたかいに なります" } },
    [5] = { false, IN_TUBES, IN_TUBES_HOW },
    [6] = { false, IN_TUBES, IN_TUBES_HOW },
    [7] = { false, IN_TUBES, IN_TUBES_HOW },
    [8] = { false, IN_ZOZO, IN_ZOZO_HOW },
    [9] = { true, { "Where Celes woke up.", "セリスが めざめた しま" }, {
        "Go back to the Solitary Island by airship and look at what glitters on the beach.",
        "ひくうていで しまに もどり はまべの ひかる ものを しらべます" } },
    [10] = { true, { "Still on the cliff above Narshe.", "いまも ナルシェの がけの うえ" }, {
        "Speak to it with your party on the cliff, and beat it.", "がけの うえで はなしかけ たおします" } },
    [11] = { true, { "In a castle older than Figaro, below the sand.", "すなの したの ふるい しろ" }, {
        "Travel with Figaro Castle until it runs into something and get off there. Beyond the cave stands the "
        "castle: Odin is the stone in its hall.",
        "フィガロじょうで すなの なかを すすむと なにかに ぶつかります\nそこで おりて どうくつを ぬけ しろの ひろまへ いしの オーディンを しらべます" } },
    [12] = { true, { "Where Odin was, somebody weeps for him.", "オーディンの しろで だれかが ないています" }, {
        "Bring Odin to the queen of stone below the castle: he becomes Raiden, and is Odin no more. Tips says how to "
        "find her.", "オーディンを もって しろの ちかの いしの じょおうの ところへ\nオーディンは ライディーンに かわります\nいきかたは コツの ページに あります" } },
    [13] = { true, { "Something flies in the ruined world's sky.", "ほろびた せかいの そらを なにかが とんでいます" }, {
        "Fly about until Doom Gaze attacks. He flees, but his wounds stay: meet him until he falls.",
        "ひくうていで とび デスゲイズに あいます にげても きずは のこるので なんども たたかいます" } },
    [14] = { true, { "In Doma, where Cyan cannot sleep in peace.", "カイエンの ゆめに くるしむ ドマじょう" }, {
        "Sleep in Doma Castle with Cyan in the party, go through his dream and beat Wrexsoul.",
        "カイエンを つれて ドマじょうで ねむります\nゆめの なかを すすみ さいごの まものを たおします" } },
    [15] = { true, { "Eight dragons keep it.", "8ひきの りゅうが まもっています" }, {
        "Beat all eight. Dragons says where they are.", "8ひき すべて たおします\nばしょは りゅうの ページに あります" } },
    [16] = { true, { "In Narshe an old man keeps a shop, and his door locked.", "ナルシェの ぶきやの ろうじんは とびらに かぎを かけています" },
        { "Take Locke along to open the door. The old man gives it as a stone, the esper, or makes a sword of it. "
        "You cannot have both now, but the colosseum trades.",
        "ロックに とびらを あけて もらいます\nいしの ままなら げんじゅう ほかは けんに なります どちらか ひとつです" } },
    [17] = { false, IN_ZOZO, IN_ZOZO_HOW },
    [18] = { false, AT_AUCTION, AT_AUCTION_HOW },
    [19] = { false, IN_TUBES, IN_TUBES_HOW },
    [20] = { false, IN_TUBES, IN_TUBES_HOW },
    [21] = { false, { "A thief in Tzen sells what he found in Vector.", "ツェンの どろぼうが ベクタで みつけた ものを うっています" }, {
        "Look for him by the trees in Tzen. He asks 3000 GP, and in the ruined world only 10.",
        "ツェンの きの そばに います 3000ギルです せかいが ほろびた あとは 10ギルです" } },
    [22] = { false, AT_AUCTION, AT_AUCTION_HOW },
    [23] = { false, IN_TUBES, IN_TUBES_HOW },
    [24] = { true, { "With the children of Mobliz.", "モブリズの こどもたちの ところ" }, {
        "Phunbaba drops it when he is driven away for the second time.", "フンババを 2どめに おいはらうと てに はいります" } },
    [25] = { true, { "In a house of pictures in Jidoor.", "ジドールの えの ある やしき" }, {
        "Owzer gives it when Chadarnook is beaten in his cellar.", "アウザーの ちかで チャダルヌークを たおすと もらえます" } },
    [26] = { true, { "Locke knows.", "ロックが しっています" }, {
        "He finds it at the end of the Phoenix Cave and gives it to you when he joins.",
        "フェニックスのどうくつの おくで みつけ なかまに なると くれます" } },
    [27] = { true, { "On the sea between Nikeah and South Figaro.", "ニケアと サウスフィガロの あいだの うみ" }, {
        "Take the ferry. It attacks on the way, and is yours when it is beaten.",
        "れんらくせんで おそってきます たおすと てに はいります" } },
    [28] = { true, { "In the desert the cactuses are waiting.", "さばくの サボテンが まっています" }, {
        "Beat ten Cactrots in the desert, and a large one comes. The stone is there when it is beaten.",
        "さばくで サボテンダーを 10たい たおすと おおきいのが きます" } },
    [29] = { true, { "Where the eight dragons go when they are beaten.", "たおされた りゅうの いく ところ" }, {
        "When you have Crusader, fly far to the north-west: the Dragon's Den is open to three parties. The Kaiser "
        "Dragon at its end leaves it.",
        "ジハードを てに いれたら ほくせいの はてへ とびます\n3つの パーティで すすみ カイザードラゴンを たおします" } },
    [30] = { true, { "At the colosseum somebody looks for a sword.", "とうぎじょうで けんを さがす だれか" }, {
        "Buy the Excalipoor at Jidoor's auction, for 500000 GP, bet it at the colosseum and win.",
        "ジドールの オークションで エクスカリパーを 500000ギルで かい とうぎじょうで かけて かちます" } }
};

/* ---- dragons ---- */

const GuideDragon guide_dragons[GUIDE_DRAGONS] = {
    { 132, 0x29B, FLAG_NEVER, FLAG_NEVER, { "On the snowy cliffs of Narshe.", "ナルシェの ゆきの がけ" }, {
        "It walks about on the way up to Tritoch.", "ヴァリガルマンダへ のぼる みちに います" } },
    { 133, 0x29A, FLAG_NEVER, FLAG_NEVER, { "On Mt. Zozo.", "ゾゾさん" }, {
        "It guards a chest on the way to Cyan. Get the chest open and it comes.", "カイエンの ところへ いく みちの はこの そばに います" } },
    { 134, FLAG_NEVER, 0x0CC, 0x36F, { "The opera has lost its audience.", "オペラざの きゃくが にげました" }, {
        "Speak with the impresario in the Opera House, and throw a switch as you did for Ultros to reach the stage.",
        "オペラざの だんちょうと はなし オルトロスの ときの ように ぶたいへ おります" } },
    { 135, FLAG_NEVER, 0x0A4, 0x6B3, { "In Kefka's Tower.", "ガレキのとう" }, {
        "It stands in the way of one of the three parties.", "3つの パーティの ひとつの みちに います" } },
    { 136, FLAG_NEVER, 0x0A4, 0x6B4, { "In Kefka's Tower.", "ガレキのとう" }, {
        "It stands in the way of one of the three parties.", "3つの パーティの ひとつの みちに います" } },
    { 137, FLAG_NEVER, 0x2DF, 0x6A1, { "In the castle below the sand.", "すなの したの しろ" }, {
        "It is below the Ancient Castle, on the way to the queen. Tips says how to get there.",
        "こだいじょうの ちか じょおうへの みちに います\nいきかたは コツの ページに あります" } },
    { 138, FLAG_NEVER, 0x2D0, 0x69C, { "In the Phoenix Cave.", "フェニックスのどうくつ" }, {
        "It walks among the lava in the lower part.", "したの ようがんの ところに います" } },
    { 139, 0x2DC, FLAG_NEVER, FLAG_NEVER, { "In the Fanatics' Tower.", "きょうしんしゃのとう" }, {
        "It is behind a door on the way up. Only magic works in the tower.",
        "のぼる とちゅうの とびらの なかに います とうでは まほうしか つかえません" } }
};

/* ---- easily missed ---- */

const GuideTip guide_tips[] = {
    { 0x006, 0x019, {
        { "Banon's question", "バナンの たのみ" },
        { "Yes and no both have their gift.", "はいにも いいえにも おくりものが あります" },
        { "Say yes and Terra is given a Gauntlet. Say no three times and speak with a Returner afterwards for a Genji "
          "Glove, which lets one hand each hold a weapon.",
          "はいで ガントレット\nいいえを 3かい いうと あとで げんじのこてが もらえます" } } },
    { 0x046, 0x0D2, {
        { "The clock of Zozo", "ゾゾの とけい" },
        { "Everybody in Zozo lies. Ask them all and see which time is left.",
          "ゾゾの ひとは みんな うそを つきます のこった じかんが こたえです" },
        { "Six o'clock, ten minutes and fifty seconds. Behind it is Edgar's Chain Saw.",
            "6じ 10ぷん 50びょう\nかいてんのこぎりが あります" } } },
    { 0x053, 0x05D, {
        { "Celes' lines", "セリスの かし" },
        { "They stand on the page in her room. Read it before you go on stage.", "がくやの がくふに あります さきに よみましょう" },
        { "First: Oh my hero. Second: I'm the darkness. Third: Must I. Then dance with Draco, pick up the flowers and "
          "carry them up to the balcony.",
          "うえ した うえ の じゅんに えらびます\nドラクゥと おどり はなを もって バルコニーへ" } } },
    { 0x070, 0x0A4, {
        { "Before the world changes", "せかいが かわる まえに" },
        { "Some things in this world cannot be had later.", "あとでは てに はいらない ものが あります" },
        { "Open the chests of places you like before you fly to the Floating Continent, and fight on the Veldt for "
          "Gau. A few chests are better left shut until later: some then hold more.",
          "またいりくへ いく まえに たからばこを あけ けものがはらで たたかいましょう\nあとの せかいで なかみが よくなる "
          "はこも あります" } } },
    { 0x09C, 0x0A4, {
        { "Wait for Shadow", "シャドウを まつ" },
        { "He only lives if somebody waits.", "だれかが またないと たすかりません" },
        { "At the edge of the continent choose to wait, and stay until five seconds are left on the clock. If you jump "
          "sooner he is gone for good.",
          "またいりくの はしで まつを えらび のこり 5びょうまで まちます\nさきに とぶと もう あえません" } } },
    { 0x0CA, FLAG_NEVER, {
        { "The stones in the tomb", "はかの いし" },
        { "The four words make a sentence, and it is written backwards.", "4つの ことばで ひとつの ぶんに なります" },
        { "ERAU, QSSI, DLRO, WEHT: the world is square. The Exp. Egg lies behind.",
          "せかいは しかくい という ぶんに ならべます\nグロウエッグが あります" } } },
    { 0x0A4, FLAG_NEVER, {
        { "The queen's five steps", "じょおうの 5ほ" },
        { "A book in the Ancient Castle tells how the queen went down to Odin.", "こだいじょうの ほんに じょおうの みちが かいてあります" },
        { "Stand before the queen's throne, take five steps down and confirm. A stair opens elsewhere in the hall.",
          "じょおうの ぎょくざの まえから したへ 5ほ あるき けってい\nかいだんが ひらきます" } } },
    { 0x0CC, FLAG_NEVER, {
        { "The cursed shield", "ちぬられたたて" },
        { "A man in Narshe gives you a shield that nobody would wear.", "ナルシェで だれも そうびしない たてを もらえます" },
        { "Win 256 battles with it on and it becomes the Paladin Shield. A Ribbon helps against its curse.",
          "そうびして 256かい たたかいに かつと えいゆうのたてに なります\nリボンが のろいを ふせぎます" } } },
    { FLAG_ALWAYS, FLAG_NEVER, {
        { "Hold to dash", "ダッシュ" },
        { "There is a quicker way to walk.", "はやく あるけます" },
        { "Hold Cancel to dash in towns and caves. Hold both page buttons in a battle to flee.",
          "とりけしを おしながら あるくと ダッシュ\nたたかいでは ページの ボタンを ふたつ おすと にげます" } } },
    { 0x053, FLAG_NEVER, {
        { "Growing with espers", "げんじゅうと せいちょう" },
        { "Which esper somebody wears when a level is gained is not all the same.", "レベルが あがる ときの げんじゅうは だいじです" },
        { "Many espers add to strength, speed, magic or HP at each new level. Their page in the menu says what. "
          "Change them just before a level.",
          "レベルが あがる ときに のうりょくが ふえる げんじゅうが います メニューで たしかめましょう" } } }
};
const unsigned guide_tips_count = COUNT(guide_tips);
