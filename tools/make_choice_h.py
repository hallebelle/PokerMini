# Generates src/choice.h (v13.41 choice chats). Run: python3 tools/make_choice_h.py > src/choice.h
import sys
POKER,WEATHER,HER,FOOD,HALL,HOME,YOU,FUTURE,FUN,MOOD=range(10)
TN=["CH_POKER","CH_WEATHER","CH_HER","CH_FOOD","CH_HALL","CH_HOME","CH_YOU","CH_FUTURE","CH_FUN","CH_MOOD"]
FL,ST,LO,DK,GD="GF_FLOWER","GF_STACK","GF_LOTION","GF_DECK","GF_GOLD"
# (topic, lvl, set, need, like, dis, prompt, [warm, playful, blunt], [tl warm, tl playful, tl blunt], reveal)
X=[]
def ex(t,l,p,o,r,s=-1,n=-1,like=None,dis=None,rv=None): X.append((t,l,s,n,like,dis,p,o,r,rv))
ex(POKER,1,"You called that last bet knowing you were beaten. Why do you keep doing that?",
 ["I like staying in the hand with you.","I'm just a generous tipper.","Folding to you feels like losing."],
 ["...Tch. That's the worst reason I've ever heard. It almost works.","A tipper. Hah. Keep tipping, then. I'll pick where we eat.","Pride. An expensive habit. At least it's an honest one."])
ex(POKER,2,"Be honest. Why do you really sit at my table? Not for the money.",
 ["To get better, and to be near you.","The insults. Best show in town.","I want to beat you someday."],
 ["Better. Near. ...Both can be arranged, if you stop sighing.","My insults are a premium service. Your bill just went up.","Someday. Write that down so I can laugh at it later."],s=0)
ex(POKER,3,"If I let you win one hand on purpose, what would you do with it?",
 ["Give it back. I'd rather win fairly.","Frame the chips and charge you to look.","Take it and not say thank you."],
 ["Hmph. Noble. I never said I would actually let you.","Frame my chips? ...That's almost clever. Almost.","Ungrateful. Good. I respect a challenger with spine."])
ex(POKER,2,"You said you wanted to beat me someday. How is that going? Don't lie.",
 ["Slowly. But you make me want to learn.","I have a plan. It involves you blinking.","Badly. I still think I'll do it."],
 ["Slow is fine. I was patient with the first hundred fools too.","Blinking. Please. My eyes have won tournaments.","Badly, but still sure. Same stubborn fool as before. Good."],n=0)
ex(WEATHER,1,"It's been grey for hours. Does bad weather make you gloomy or lazy?",
 ["Lazy. I'd stay in with you all day.","Dangerous. I buy soup and blame the sky.","Neither. Weather is just weather."],
 ["Staying in, hm? ...Don't say it so easily.","Soup! Fine. Buy enough for me too.","So dull. A cloud does more for the mood than you do."])
ex(WEATHER,2,"Hot day or cold day, I dress the same. You never notice, do you?",
 ["I notice. You always look composed.","Of course I do. I hide it well.","No. Should I?"],
 ["Composed. Hm. I'll take that as a compliment.","You hide nothing. You're a terrible liar.","Yes, you should. Learn to look. It's an easy skill."])
ex(WEATHER,3,"I like it when it rains at night. Do you? Don't just say yes.",
 ["I do. Rain makes the room feel safe.","Only so the neighbours stay home.","Not really. It ruins my shoes."],
 ["Safe. ...Yes. That's exactly how it feels. I won't say it twice.","Ha. Neighbours. You find a joke even in the rain.","Shoes. Of course. Some people have no romance in them at all."],s=1)
ex(WEATHER,3,"It's raining again. You told me you like it. Truth or flattery?",
 ["True. I like it more when you're near.","Both, obviously.","I said it to keep you talking."],
 ["...Hm. Then stand here and listen to it with me a while.","Both. Naturally. I expected nothing less from you.","At least you admit it. Careful. I remember lies."],n=1)
ex(HER,2,"People always ask how I got so good. You never ask. Why not?",
 ["I thought you'd tell me when ready.","I'm scared the answer is luck.","You'd brag anyway."],
 ["...Patient. Strange. Most want the story right away.","Luck! I'd rather lose a finger. It was talent and cruelty.","True. Fine. I brag well. Ask anyway next time."])
ex(HER,3,"My first game was in a back room with older men. Want to hear how it went?",
 ["Yes. Everything. I want to know you.","Did you steal their cards or hearts?","Only if you win in the end."],
 ["Everything? Hmph. Fine. ...Just the beginning, tonight.","Cards. Hearts are bad value. Though... there was a waiter.","Of course I win in the end. I don't tell stories where I lose."],s=2)
ex(HER,3,"I told you about my first game. Nobody else gets that story. Do you remember it?",
 ["Every word. I kept it safe.","The waiter. I remember the waiter.","Mostly. The details are hazy."],
 ["...Good. Keep it that way. It isn't for anyone else.","The waiter! You're impossible. That was a sad story.","Hazy. Of course. ...Next time, listen with your whole head."],n=2)
ex(HER,4,"Do I frighten you? Everyone else is a little frightened. You can say it.",
 ["Not anymore. You make me feel calm.","Terrified. I sleep with the lights on.","No. You bark more than you bite."],
 ["Calm. That's... new. Careful, I might get used to it.","Good. A healthy fear. Leave one light on for me.","Bark. Hmph. Don't test how much I bite."])
ex(FOOD,1,"What do you eat after a bad day? Don't say anything healthy.",
 ["Anything you'd cook for me.","A whole pizza. Lying down. Alone.","Instant noodles. They work."],
 ["Cook? Me? ...Fine. Maybe eggs. Don't expect miracles.","Lying down. Disgraceful. Save me two slices.","Noodles. Practical. Sad, but practical."])
ex(FOOD,2,"I counted my chips yesterday and felt calm. A neat stack is soothing. Don't laugh.",
 ["Security feels like warmth. I get it.","A woman who loves her chips. Shocking.","Then you're easy to buy."],
 ["Warmth and security. ...You listen better than you play.","Mock all you like. A stack on the table never lets me down.","Buy me? Try. I'd charge you interest."],like=ST,
 rv="Between us: a tidy money stack would please me this week.")
ex(FOOD,3,"You still haven't cooked for me. Are you afraid of the stove or of me?",
 ["Of failing you. But I'll cook for you.","Of the stove. It has attitude.","I can't cook. You'd regret it."],
 ["Hmph. A promise! I'll hold you to it, with a fork.","Attitude? Then you two are a perfect match.","Regret is cheap. Try anyway. I'll lower my standards. A little."],s=4)
ex(FOOD,3,"You said you would cook for me. Is that a promise or only words?",
 ["A promise. Tell me what you'd like.","A promise. Fire extinguisher included.","Words, mostly. I'm busy."],
 ["Hm. Something simple. Surprise me. ...Without burning it.","Fire extinguisher. Wise. Keep it within reach, please.","Busy. Naturally. Don't promise things you won't do."],n=4)
ex(HALL,1,"People in the hallway stare when you walk by. Does it bother you?",
 ["Not if you're walking beside me.","I wave and make them uncomfortable.","They should mind their own business."],
 ["...Beside you. Hm. Stand up straight, then.","You wave? ...Do it again tomorrow. I'll watch.","They should. They won't. People never learn."])
ex(HALL,2,"A neighbour asked me about you today. Guess what I said.",
 ["That I matter to you?","That I'm rich and mysterious?","That I'm bad at poker."],
 ["...Something like that. I said you were tolerable.","Poor and loud. But I said mysterious. Be grateful.","I said it with more style. Don't be proud of it."])
ex(HALL,3,"When you pass my door at night, do you slow down? I hear you.",
 ["Yes. I hope you'll open it.","Only to check for monsters.","No. The floor squeaks."],
 ["Hope... Hmph. Keep hoping, quietly. I'm listening.","Monsters. The only monster here is me.","The floor squeaks. How romantic. Fine, I'll fix the floor."])
ex(HOME,2,"This place feels too bare. It needs something green, something alive.",
 ["I'll find something nice for you.","A cactus. Tough, like you.","It needs furniture, not plants."],
 ["...Nice. Not too big. I can't water a jungle.","A cactus? Funny. Prickly things can bloom too, you know.","Furniture has no soul. But you can't help it."],like=FL,
 rv="If you bring flowers this week, I won't pretend I don't care.")
ex(HOME,3,"Do you ever feel at home here, or are you still just visiting?",
 ["I feel at home when you're here.","A long visitor. The rent is steep.","Still visiting. It's not mine yet."],
 ["...Hm. Then I'll stay a little longer, to keep it that way.","Steep rent. Pay it in stories. Start tonight.","Honest. Give it time. It'll fit like a glove, eventually."])
ex(HOME,4,"If you could change one thing about this place, what would it be?",
 ["Nothing. It's perfect with you in it.","A bigger sofa. For the dramatic sighs.","The wallpaper. It's depressing."],
 ["You... Stop that. It's far too cheesy and far too good.","The sofa suits my sighs, thank you. It stays.","Depressing? That wallpaper has character. Terrible character."])
ex(YOU,2,"Tell me something about you that nobody here knows.",
 ["I'm braver when you're watching.","I once won a goldfish at a fair.","I'm broke more often than you think."],
 ["...Hm. A surprising answer. I'll keep it.","A goldfish. I would have mocked you. Instead I'm curious.","Hmph. Pride and poverty. A classic."])
ex(YOU,3,"That first day you walked in, did you think you'd stay? Truthfully.",
 ["I was scared. But I wanted to stay.","I thought: free snacks. That's it.","No. I figured you'd throw me out."],
 ["Scared and stubborn. ...That's how all the good ones start.","Free snacks! Terrible reason. It worked, though.","I almost did. Count yourself lucky. Don't repeat it."],s=5)
ex(YOU,3,"You told me you were scared that first day. Still, or has it faded?",
 ["A little. But now it's a good kind.","Terrified. Of your cooking threats.","No. I got used to you."],
 ["...Good. A little fear keeps you sharp. Stay sharp for me.","Threats are my best seasoning. Brave of you.","Used to me. ...That's the closest thing to a compliment so far."],n=5)
ex(YOU,4,"People try to impress me with shiny things. It always makes me suspicious.",
 ["I'd rather impress you with who I am.","Noted. No glitter. Only mud.","Shiny things cost money. I know."],
 ["...Nice answer. Keep that attitude. Shine is cheap.","Mud. Wonderful. At least you're original.","True. And they always arrive with a price tag attached."],dis=GD,
 rv="So no gold bars, please. They make me feel like I'm being paid off.")
ex(FUTURE,3,"Where do you see yourself in five years? Don't say 'with you'.",
 ["With you. Sorry, I can't help it.","On a yacht, losing money to you.","Honestly, I have no idea."],
 ["I told you not to say it. ...Fine. Say it again later.","A yacht. Good. I'll have a deckchair. You'll hold the drinks.","Honest. Rare. Find an idea, and soon."])
ex(FUTURE,4,"If money didn't matter, where would you go first?",
 ["Anywhere you wanted to go.","Somewhere with beaches and no clocks.","Nowhere. I like it here."],
 ["Anywhere? Hmph. Dangerous words. I have a long list.","No clocks. ...I could live there for a week.","Hm. Loyal. Boring, but loyal."],s=3)
ex(FUTURE,4,"You said you'd take me anywhere. I've been thinking about my list.",
 ["I meant it. Let's pick the first stop.","Start with the cheap ones, please.","That was a figure of speech."],
 ["The first stop: somewhere quiet, with a view. ...Start saving.","Cheap? Never. I travel in style, you fool.","Careful. I don't like it when promises become speeches."],n=3)
ex(FUTURE,5,"Do you think this lasts? Us. Be careful how you answer.",
 ["I'll do everything to make it last.","Longer than your winning streak.","I don't know. Nobody does."],
 ["...Everything. I will hold you to that. Mostly with my eyes.","My winning streak is ancient. Oh, you're so rude.","True. I'd still like it if you tried to lie."])
ex(FUN,1,"Best way to spend a free evening? Poker isn't an answer.",
 ["Sitting next to you, doing nothing.","Karaoke. I do all the voices.","Sleep. Free evenings are rare."],
 ["Nothing. ...That's rarer than you think. Not bad.","All the voices. I would pay to see that. Once.","Sleep. So sensible. So terribly dull."])
ex(FUN,2,"My favourite cards are worn out. Nothing feels right in my hands anymore.",
 ["I'll find you a deck that feels right.","Stop dealing with your teeth.","Cards are cards. Just play."],
 ["...Good. Something smooth. Not cheap. I'll know.","My teeth?! ...Fine. Fair. They were only that once.","Cards are cards, and you are a peasant. Play on."],like=DK,
 rv="A fresh deck would cheer me up this week. I'm easy to please.")
ex(FUN,3,"I haven't been out in ages. Take me somewhere fun. Just say you will.",
 ["I will. A real evening, just us.","Bowling. I'll lose on purpose.","Too tired lately. Maybe later."],
 ["Just us. ...Good. I'll wear something that deserves it.","Lose on purpose? Never. Don't insult me with mercy.","Later. The word of the weak. I'll remember you said it."],s=6)
ex(FUN,3,"You promised me a fun evening out. I haven't forgotten. Have you?",
 ["Never. Pick the night and I'll plan it.","Forgotten? I've planned it all week.","Honestly, I forgot."],
 ["...Good. Friday. No excuses. I'll even smile.","Planning! Lies. But charming lies. Keep going.","Forgot. ...That's what I get for trusting a mortal."],n=6)
ex(MOOD,2,"My shoulders ache. Poker is hard on the body. Nobody warns you.",
 ["Then rest. I'll take care of you.","Sit straighter, your majesty.","Then stop leaning over the chips."],
 ["...Take care of me. I'm not used to the sound of it.","Majesty. Hm. That one I'll allow. Once.","Lecture me again and see what happens to your chips."],like=LO,
 rv="A nice body lotion would do wonders after those long nights.")
ex(MOOD,3,"On bad nights I don't want advice. I want someone to just listen.",
 ["Then I'll listen. Every time.","I'll nod and say wow a lot.","Listening isn't my thing. I fix things."],
 ["Every time. ...I'll test that. Prepare yourself.","Wow. Perfect. That's all I ask. Wow, and more wow.","I know. I'll tell you when I want fixing. Which is rare."],s=7)
ex(MOOD,3,"It was a heavy day. You said you'd listen. So listen.",
 ["I'm here. Take your time.","Wow. Truly. Wow. Tell me more.","Fine. But I'll tell you what to do."],
 ["...Thank you. I'll tell you later. Just sit here a minute.","Wow, he says. Annoying. ...It helped, though.","I told you. No advice. Please be quiet."],n=7)
ex(MOOD,5,"I'm in a strange mood. Soft. Don't make a big deal of it.",
 ["Then I'll just sit here quietly.","Soft? Quick, someone call a doctor.","You get soft often now. I like it."],
 ["...Quietly. Yes. That's the perfect thing.","Call a doctor and I'll call a taxi. For you.","Don't like it so loudly. ...But yes. So do I."])

TELL={
"MOOD_T":["...You came. Good. I was hoping it would be quiet today.","Sit. I'm in a gentle mood. Don't waste it.","I slept well. Ask me something nice.","Today the world feels softer. Don't ruin it.","Hm. It's you. I'm pleased, though I won't say it twice."],
"MOOD_G":["Well, well. Look who wandered in. Entertain me.","I'm bored, and you're the only toy in the room.","Come closer. I feel like playing games today.","Ah, my favourite target. Say something funny.","I'm in a mischievous mood. Choose your words carefully."],
"MOOD_P":["Don't start. I've had a long day and no patience.","If you say something stupid, I'll hear it. Twice.","I'm not in the mood. Talk, but be careful.","Everything annoys me today. Including you. Mostly you.","Be brief. And sharp. I'm in no mood for fluff."],
"GOOD":["...That was well put. Don't let it go to your head.","Hm. That landed right. You can be clever, sometimes.","Exactly what I wanted to hear. How annoying of you.","Well. That earns you a smile. Don't ask where.","You read me right today. Impressive.","Mm. Yes. That's the kind of answer I like."],
"NEU":["Hm. Acceptable. Not great, not terrible.","That'll do. Try harder next time.","Mm. Fine. I wanted something different, but fine.","Not what I hoped for, but I'll let it pass.","It wasn't wrong. It just wasn't right either.","Passable. I've heard worse. I've heard better."]}
POOLNAME={"MOOD_T":"R_CM_MOOD_T","MOOD_G":"R_CM_MOOD_G","MOOD_P":"R_CM_MOOD_P","GOOD":"R_CM_GOOD","NEU":"R_CM_NEU"}

def lines_of(s,w=46):
    n=1;c=0
    for word in s.split(' '):
        L=len(word)
        if c==0: c=L
        elif c+1+L<=w: c+=1+L
        else: n+=1;c=L
    return n
bad=0
ALLOWED=set(chr(i) for i in range(32,91))
def chk(s,maxlines=3,maxlen=None,what=""):
    global bad
    u=s.upper()
    if any(ch not in ALLOWED or ch in '|' for ch in u): print("BAD CHAR",what,s,file=sys.stderr); bad+=1
    if '"' in s or '\\' in s or '%' in s: print("BAD QUOTE/%",what,s,file=sys.stderr); bad+=1
    if maxlen and len(s)>maxlen: print("TOO LONG",len(s),what,s,file=sys.stderr); bad+=1
    if lines_of(s)>maxlines: print("TOO MANY LINES",what,s,file=sys.stderr); bad+=1
for e in X:
    t,l,s,n,like,dis,p,o,r,rv=e
    chk(p,3,what="prompt"); [chk(x,1,40,"option") for x in o]; [chk(x,3,what="tl") for x in r]
    if rv: chk(rv,3,what="rv")
    assert not(like and dis)
for k,v in TELL.items(): [chk(x,3,what=k) for x in v]
# prompt + options box: lines of prompt + 3 options
for e in X:
    assert lines_of(e[6])<=3
if bad: sys.exit(1)

def c(s): return '"'+s.replace('\\','\\\\').replace('"','\\"')+'"'
out=[]
out.append('''/* Poker Mini v13.41 - CHOICE CHATS in her room. Pure data (included at the end of lines.h, after talk.h). GENERATED by tools/make_choice_h.py; edit the texts in talk.txt (section CM_EXCHANGES) or in the script.
   One exchange: she says PROMPT, you pick one of three TONES (warm / playful / blunt); TL[tone] is her answer to the tone you picked. Her mood of the day (tender / teasing / prickly, see g_mood in logic.h)
   decides whether the tone landed well, so-so or badly; the verdict page after the answer comes from R_CM_GOOD / R_CM_NEU (a bad one uses C_FAIL). RV = what she lets slip when it did not go badly (a taste).
   topic = CH_ topic, lvl = romance level that opens it, set = memory flag made when it did not go badly (-1 none), need = memory flag a CALLBACK needs (-1 = a normal exchange), like / dis = a GF_ gift kind + 1 she
   likes / dislikes for a few days (0 none).
   Text limits: prompt, tl, rv: one dialogue page (3 lines of 46 characters); options: 40 characters (the game writes WARM / PLAY / BLUNT in front). Upper case font: no [ ] { } ~ ^ _ ` | and no percent sign. */
#ifndef PQ_CHOICE_H
#define PQ_CHOICE_H
typedef struct { signed char topic, lvl, set, need, like, dis; const char *prompt, *opt[3], *tl[3], *rv; } Choice;
#define CM_OPT_MAX 40
''')
for k,v in TELL.items():
    out.append("POOL(%s,\n%s);\n"%(POOLNAME[k],",\n".join("    "+c(x) for x in v)))
out.append("static const Choice CM_D[] = {")
for e in X:
    t,l,s,n,like,dis,p,o,r,rv=e
    lk = "%s + 1"%like if like else "0"; ds="%s + 1"%dis if dis else "0"
    out.append("    {%s, %d, %d, %d, %s, %s,\n     %s,\n     {%s},\n     {%s},\n     %s},"%(TN[t],l,s,n,lk,ds,c(p),", ".join(c(x) for x in o),",\n      ".join(c(x) for x in r),c(rv) if rv else "NULL"))
out.append("};\nstatic const Choice *CM = CM_D;\nstatic int CM_N = (int)(sizeof(CM_D) / sizeof(CM_D[0]));\n#endif")
print("\n".join(out))
print("exchanges",len(X),file=sys.stderr)
