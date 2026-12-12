local M=Rules
local function run(moves)
    local g=M.start(1,1)
    M.step(g,"down")
    for _,k in ipairs(moves) do M.step(g,k) end
    return g
end
local g=run({})
M.step(g)
assert(g.pos==162)
M.step(g)
assert(g.pos==242)
M.step(g)
assert(g.pos==242 and g.dir==-80)
for tile,expected in pairs({[16]=128,[18]=24,[6]=7}) do
    g=run({})
    g.map[83]=tile
    M.step(g,"right"); M.step(g)
    assert(g.map[83]==expected)
end
g=run({"right"})
g.map[84]=128; M.step(g,"right")
assert(g.pos==85 and g.status=="running")
g.map[86]=16; M.step(g,"right"); assert(g.map[86]==16)
g.map[88]=32; M.step(g); assert(g.map[88]==24 and g.dir==-1)
g.map[86]=128;g.map[85]=128;M.step(g,"left");assert(g.status=="lost")
print("Hazards, jumping and wall collisions OK")

local direction={U="up",L="left",D="down",R="right"}
local jump={[80]="down",[-80]="up",[1]="right",[-1]="left"}
local n=0
for _,route in ipairs(Routes) do
    n=n+1
    local game=M.start(n,1)
    assert(#game.map==2000)
    M.step(game,"down")
    for i=1,#route do
        local c=route:sub(i,i)
        M.step(game,c=="J" and jump[game.dir] or direction[c])
    end
    assert(game.status=="won","maze "..n.." ended at "..game.pos.." "..game.status)
end
assert(n==101)
print("Replayed all 101 mazes")

-- Reproducible property tests across every map and speed.
local seed=1983
local function rand(n)
    seed=seed*48271%2147483647
    return seed%n+1
end
local keys={"up","down","left","right"}
for i=1,101 do
    local game=M.start(i,rand(9))
    M.step(game,"down")
    for j=1,500 do
        if game.status~="running" then
            game=M.start(i,rand(9)); M.step(game,"down")
        end
        local old,dir=game.pos,game.dir
        local tile=game.map[old]
        M.step(game,keys[rand(7)])
        local diff=game.pos-old
        assert(jump[game.dir] and #game.map==2000 and game.pos>=1 and game.pos<=2000)
        assert(diff==0 or jump[diff] or diff==2*dir)
        if diff~=0 and game.status=="running" then
            assert(game.map[game.pos]<19)
            assert(game.map[old]==(tile==16 and 128 or tile==18 and 24 or 7))
        end
        if game.status=="won" then assert(game.pos==1999) end
        if game.status=="lost" then assert(game.map[game.pos]==128) end
    end
end
print("50500 property cases passed (seed 1983)")
local S=Session
local function send(k) update(0,k) end
send("space");update(3000,"");send("9");assert(S.screen=="players")
send("2");send("n");send("1");send("9")
assert(S.speeds[1]==1 and S.speeds[2]==9)
send("1");send("n");send("1");send("0");send("2");send("enter")
assert(S.screen=="maze" and S.answer=="")
send("1");send("enter");update(1000,"")
send("esc");send("1");send("1");send("enter");update(1000,"")
send("down")
for c in Routes[1]:gmatch(".") do
    if c=="." then update(S.run.delay,"")
    else send(c=="J" and jump[S.run.dir] or direction[c]) end
end
assert(S.screen=="won")
update(1400,""); assert(S.screen=="initials")
send("a");send("b");send("c");send("enter")
local archive=save_scores()
load_scores(archive);assert(S.hall[1][1].name=="ABC")
send("space");assert(S.player==2 and S.run.speed==9)
print("Multiplayer, menus and record storage OK")

-- Points at the survival threshold and maximum time. No score for an
-- unfinished timed run. Check the player's turn after the second run.
local scoregame=M.start(11,2)
for i=1,50 do scoregame.map[i]=7 end
scoregame.status="lost"
assert(M.score(scoregame)==200)
scoregame.map[51]=7
assert(M.score(scoregame)==306)
scoregame.status="won";scoregame.elapsed=401000
assert(M.score(scoregame)==6000)
send("esc"); send("2"); send("n"); send("n"); send("y"); send("2"); send("n"); send("y")
send("1"); send("enter"); update(1000,"")
assert(S.mode==2 and S.screen=="ready" and S.count==2)
for i=1,2 do
    send("down"); S.run.map[S.run.pos+80]=128
    update(S.run.delay,"")
    assert(S.screen=="lost")
    update(1000,""); assert(S.screen=="result" and not S.results[i].won)
    update(2500,"")
end
assert(S.screen=="summary")
send("space");assert(S.screen=="ready" and S.player==1)
print("Points threshold, timer and round summary OK")

scoregame.elapsed=0
scoregame.speed=1
for i,factor in ipairs({1,3,5,9,15,27,46,81,140,243,3787}) do
    scoregame.n=1+(i-1)*10
    assert(M.score(scoregame)==factor*2000)
end
print("Level factors OK")
