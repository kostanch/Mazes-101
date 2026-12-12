-- IBM text attributes, as used in the original screen buffer.
local tome, index = ...
local M = {}
local path, wall, pool, seen = 6, 24, 128, 7
local trap, gate, invisible, finish = 16, 18, 32, 64
local normal = {path,wall,pool}
local extra = {[0]=0,trap,gate,invisible}
local directions = {up=-80,down=80,left=-1,right=1}

local function offset(n)
    return 5 * (string.unpack("<I2",index,2*n-1)-1)
end

function M.decode(n)
    assert(n>=1 and n<=101)
    local board, escape = {}, false
    for i=offset(n)+1,offset(n+1) do
        for shift=6,0,-2 do
            local code = (tome:byte(i) >> shift) & 3
            if escape then
                board[#board+1], escape = extra[code], false
            elseif code==0 then
                escape = true
            else
                board[#board+1] = normal[code]
            end
            if #board==2000 then
                -- Two walkable cells disguised as walls in the last maze.
                if n==101 then board[1438],board[1839] = 10,10 end
                board[2], board[1999] = wall,finish
                return board
            end
        end
    end
    error("Truncated TOME record")
end

function M.start(n,speed)
    return {map=M.decode(n), n=n, speed=speed, pos=82, dir=80,
            elapsed=0, delay=(12-speed)*30, status="ready"}
end

local function leave(g)
    local tile=g.map[g.pos]
    if tile==trap then g.map[g.pos]=pool
    elseif tile==gate then g.map[g.pos]=wall
    else g.map[g.pos]=seen end
end

local function end_run(g,p,v)
    g.map[g.pos]=seen
    g.pos=p
    g.status=v==finish and "won" or "lost"
    return g.status
end

-- A clock tick moves one square. A key interrupt turns immediately or jumps.
function M.step(g,key)
    if g.status=="ready" then
        if key=="down" then g.status="running" end
        return
    end
    if g.status~="running" then return end
    local d=directions[key] or g.dir
    local jump=key~=nil and d==g.dir
    local p=g.pos+d
    local first=g.map[p]
    if not first or first==wall or first==invisible then
        if first==invisible then g.map[p]=wall end
        if d==g.dir then g.dir=-d end
        if d==g.dir or first==invisible or not key or jump then return "bounce" end
        return
    end
    if first==finish then return end_run(g,p,first) end
    if jump then
        local landing=g.map[p+d]
        if landing==wall or landing==invisible or not landing then
            if landing==invisible then g.map[p+d]=wall end
            if first==pool then return end_run(g,p,pool) end
            leave(g)
            g.pos,g.dir=p,-d
            return "bounce"
        end
        p=p+d
    end
    local target=g.map[p]
    if target==pool or target==finish then return end_run(g,p,target) end
    leave(g)
    g.pos,g.dir=p,d
    return "move"
end

function M.level(n) return (n-1)//10+1 end

function M.score(g)
    local level=M.level(g.n)
    if level==11 then level=15 end
    local base=0
    if g.status=="won" then
        local seconds=g.elapsed//1000
        if seconds>400 then seconds=400 end
        base=2000-2.5*seconds
    else
        for i=1,2000 do if g.map[i]==seen then base=base+1 end end
    end
    -- BASIC computes INT(3 ^ (level * .5)) before multiplying.
    local factor=base<51 and level or (3^(level/2))//1
    return (base*g.speed*factor)//1
end
return M
