// SPDX-License-Identifier: GPL-3.0-or-later
// RCT 1.01. Printed pp. 1–2, see CREDITS. Z=A1, 1=C2, C=C3, c=C4,
// i=C5, j=D5 ... o=B5. # applies to one head (including carried sharps).
// Free columns in reading order, / switches to lower staff within a column.
// : black head, ? little note, = tied endpoint, [ ] other arcs, ( ) port
// and pince signs, ~ cadence, ^ arpeggio. Spaces separate columns. The
// repeated endpoints of arcs remain here even where one key stays down.
static const char *const free_line[]={
    // System 1. C1 over F3.
    "/A) /6 [e a i]",
    "/:A /:6 /=6B [e #g j]",
    "/:B /:6 /=6c [e a] :k :j :i :b :a :g :f :e",
    "(:f) :d :f :f~ :e",
    "[ce^/:A /:G /:F /:E /:D /:C /:7 /:6",
    "A:e]/F :f :e =Ad/:=F /:E /:D /:C /:7 /:6",
    // System 2. D and A held while the bass turns.
    "=A=d/:#5~ /:#4 /:3 /:#4 /:#5 /:6 /:7",
    ":E:B:d/(:C) :e :A:c~ [:B/:6 :c",
    ":A]/E (:B :G :B :e =B=e)",
    "/:E /:3 /=3#F [B #d a]",
    "/:#F /:3 /=3G [A e b]/:=G /:#F /:E /:D /:C /:7 /:6 /:5",
    ":c:=e:=b^/(6) :i :b :a :g :#f :e",
    // System 3
    ":#d~/=6A :e :#f :g :a :#f",
    "/G :b [g e #i] /#F :b [a #f #j]",
    "/E :b :a [g b k] /7 [#f b j]",
    "/:B /:A /:B e=b=j/:#G~ /:A /:B",
    "/C [:k :j :i :a] :=a:l/:D :b",
    // System 4. G2 over F3. Small double-stemmed E and small F.
    "(:i):k/:A /:G :#i:k [?k #jn]/#F :o :n :o",
    ":o/A :n :m~ :#l",
    "[?#l (:j:o]/E#G :n :#m :#l :k :j",
    ":i~/A :k n :i (b=n/E j~/3 #m",
    "aikn^/Z6)"
};

// Measured part. One eighth per position, - sustains, . rests. Upper,
// bass, then auxiliary parts. = plus pitch shows a tied head explicitly.
// A slash before an extra voice puts it on the lower staff.
static const char *const bars[][7]={
    {"=nki ljb kia ki#g","=6-----------","/=Z-----------"},
    // p. 2 system 1
    {"iae b#gd cea Ba#g","=6-----------","/=Z-----------"},
    {"acd efg =g-- =gfe","6-----=6--#5--","...c-- dcd B--"},
    {"cBc .a- =agf g--","6-----5-----","...ecB ---=BcB"},
    // C3 at the barline
    {"=gfe f-- e-- =e--","4-----3-----","A-- =AAB .dc BAG"},
    {"=edc d-- =d-- cdc","2-----3-----","#F-- =#FBA #GE#G A--"},
    {"=A.. ... B-----","=3----- .ED C7E","BGe #fA#f g-----"},
    {"=gag #fge #dB#d e#ce","6-----A--G--","c--........."},
    // System 2, C1. C sharp carried in the repeated bass figure.
    {"#f#d#f gag #f-B #f-b","#F--E-- 7#C#D 7#C#D","...e--......"},
    {"g-e g-i a-d a-j","E#FG E#FG #FE#F DE#F"},
    {"b-e b-k #i-#f #i-#l","G#FG E#FG AGA #FGA"},
    {"#j#i#j b#i#j k#lk b#jk","B-- A-- G-- ..e"},
    {"#lm#l bm#l mnm bnm","#F-- ..#d E-- ..e"},
    {"non bon onm #l-k","#D-- ..#F 5-6 7-2"},
    // System 3
    {"kk#l mnm anm #lmk","5-- e-- #c-- A--"},
    {"ljk lml gml klj","D-- d-- B-- G--"},
    {"kij klk #fmk jk#i","C-- c-- A-- #F--"},
    {"jbi jkj ekj ijb","7-- B-- #G-- E--"},
    {"iai iji dji bia","6-- A-- F-- D--"},
    {"#ge#g a#fa b#gb iji","E-- C-- 7-- 6--",".........a--"},
    // System 4
    {"b-- k-- i-- k--","E#F#G E#F#G ABc ABc"},
    {"b-- k-- i-- k--","#GAB E#F#G ABc ABc"},
    {"b-- k-- ijk ijk","#GAB E#F#G A-- 6--"},
    {"lkj iba #gab e#f#g","D----- E-----","/......B-----"},
    // Back to C3 halfway through 25, F5 in 26.
    {"abi b-a aec fdB","C-D E-5 6-----","/A--........."},
    {"ecA dB#G cAE B#GD","6-- 3-- 1-- 3--"},
    {"A-----------","Z-----------","E-----------","C-----------",
     "/1-----------","/3-----------","/6-----------"}
};
