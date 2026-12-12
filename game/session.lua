-- Session, keyboard dialogue and score archive. No platform or rendering API.
local rules = ...
local S = {screen="logo", age=0, n=1, player=1, speeds={}, count=1,
           mode=1, sound=true, answer="", results={}, hall={}, dirty=false}
local arrows = {left=true,right=true,up=true,down=true}
local function switch(name)
    S.screen, S.answer, S.age = name, "", 0
end

function load_scores(text)
    S.hall={}
    for i=1,11 do S.hall[i]={} end
    for level,score,name in text:gmatch("(%d+):(%d+):([%w ]*)\n") do
        local group=S.hall[tonumber(level)]
        if group and #group<3 and #name<=3 and #score<=9 then
            group[#group+1]={name=name,score=tonumber(score)}
        end
    end
    S.dirty=false
end
load_scores("")

function save_scores()
    local lines={}
    for i,group in ipairs(S.hall) do
        for _,entry in ipairs(group) do
            lines[#lines+1]=string.format("%d:%d:%s\n",i,entry.score,entry.name)
        end
    end
    S.dirty=false
    return table.concat(lines)
end

local function prepare()
    S.run=rules.start(S.n,S.speeds[S.player])
    S.wait=S.run.delay
    switch("ready")
end

local function next_player()
    S.player=S.player+1
    if S.player>S.count then
        S.player=1
        if S.count>1 and S.mode~=3 then switch("summary"); return end
    end
    prepare()
end

local function travel()
    S.player,S.results=1,{}
    S.level=rules.level(S.n)
    if S.mode==1 and #S.hall[S.level]>0 then switch("hall")
    else switch("travel") end
end

local function end_run()
    local g=S.run
    local points=rules.score(g)
    S.results[S.player]={score=points,seconds=g.elapsed//1000,won=g.status=="won"}
    S.rank=nil
    if S.mode==1 and points>0 then
        local group=S.hall[S.level]
        for i=1,3 do
            if not group[i] or group[i].score<points then S.rank=i;break end
        end
    end
    if S.mode==3 then next_player()
    elseif S.rank then switch("initials")
    else switch("result") end
end

local function move(k)
    local event=rules.step(S.run,k)
    if event=="lost" or event=="won" then
        switch(event)
        S.tone=S.sound and event or ""
    elseif event=="bounce" then S.tone="bounce"
    elseif event=="move" then S.tone=S.sound and "step" or "" end
end

local function begin()
    S.player,S.changing=1,false
    switch("players")
end

local function select_speed()
    S.player=1
    switch(S.count==1 and "speed" or "same")
end
local function after_speed()
    S.player=1
    switch(S.changing and "change_mode" or "mode")
end
local function invalid() S.tone="error" end

local function input(k)
    local page=S.screen
    local num=tonumber(k)
    local yes=k=="y"
    if page=="logo" then
        if k=="space" then switch("title"); S.tone="title" end
    elseif page=="ready" then
        if k=="esc" then switch("options")
        elseif k=="down" then rules.step(S.run,k); switch("running") end
    elseif page=="running" then
        if arrows[k] then move(k); S.wait=S.run.delay end
    elseif page=="title" or page=="travel" or page=="won" or page=="lost"
        or page=="master" or page=="result" or page=="bye" then return
    elseif page=="summary" then
        if k=="space" then prepare() end
    elseif page=="hall" then
        if k=="space" then switch("travel") end
    elseif page=="initials" then
        if k=="back" then S.answer=S.answer:sub(1,-2)
        elseif k=="enter" and #S.answer>0 then
            local group=S.hall[S.level]
            table.insert(group,S.rank,{score=S.results[S.player].score,name=S.answer})
            group[4]=nil
            S.dirty=true
            switch("hall_after")
        elseif #S.answer<3 and k:match("^%w$") then S.answer=S.answer..k:upper()
        else invalid() end
    elseif page=="hall_after" then
        if k=="space" then next_player() end
    elseif k=="esc" then begin()
    elseif page=="options" then
        if k=="1" then switch("maze")
        elseif k=="2" then S.changing=true; switch("change_players")
        elseif k=="3" then switch("bye")
        else invalid() end
    elseif page=="players" then
        if not num or num<1 or num>8 then invalid(); return end
        S.count=num
        if S.changing then
            for i=1,num do S.speeds[i]=S.speeds[i] or S.speeds[1] end
            switch("change_speed")
        else select_speed() end
    elseif page=="speed" then
        if not num or num<1 or num>9 then invalid(); return end
        S.speeds[S.player]=num
        if S.same then
            for i=1,S.count do S.speeds[i]=num end
        elseif S.player<S.count then S.player=S.player+1; return end
        after_speed()
    elseif page=="mode" then
        if not num or num<1 or num>3 then invalid(); return end
        S.mode=num; switch("sound")
    elseif page=="maze" then
        if k=="back" then S.answer=S.answer:sub(1,-2)
        elseif k=="enter" then
            local n=tonumber(S.answer)
            if n and n>=1 and n<=101 then S.n=n; travel()
            else S.answer=""; invalid() end
        elseif num and #S.answer<3 then S.answer=S.answer..k
        else invalid() end
    elseif not yes and k~="n" then invalid()
    elseif page=="same" then S.same=yes; switch("speed")
    elseif page=="sound" then
        S.sound=yes
        switch(S.changing and "change_maze" or "maze")
    elseif page=="change_players" then switch(yes and "players" or "change_speed")
    elseif page=="change_speed" then
        if yes then select_speed() else after_speed() end
    elseif page=="change_mode" then switch(yes and "mode" or "sound")
    elseif page=="change_maze" then
        if yes then switch("maze") else travel() end
    end
end
function update(dt,k)
    S.tone=""
    S.age=S.age+dt
    local page=S.screen
    if page=="title" and S.age>=3000 then begin()
    elseif page=="travel" and S.age>=950 then prepare()
    elseif page=="result" and S.age>=2400 then next_player()
    elseif page=="won" and S.n==101 and S.age>=1300 then switch("master")
    elseif page=="master" and S.age>=4800 then end_run()
    elseif (page=="won" or page=="lost") and S.age>=(page=="won" and 1350 or 900) then end_run()
    elseif page=="running" then
        S.run.elapsed=S.run.elapsed+dt
        S.wait=S.wait-dt
        while S.wait<=0 and S.screen=="running" do
            move(nil)
            S.wait=S.wait+S.run.delay
        end
    end
    if k~="" and page==S.screen then input(k) end
    return S.tone,S.dirty
end
return S
