import {readFileSync} from "node:fs";
import {runInNewContext,Script} from "node:vm";
import assert from "node:assert/strict";
const html=readFileSync("build/web/Mazes.html","utf-8");
const js=html.split("<script>")[1].split("</script>")[0];
new Script(js);
const api=await runInNewContext(js.split("function play(")[0]+"loadGame()",{atob});
const read=()=>Buffer.from(new Uint8Array(api.memory.buffer,api.frame(),720*350*4));
const logo=read();
assert.equal(logo[3],255);
assert.ok(api.synth(api.update(0,32))>0);
api.update(1800,0);
assert.notDeepEqual(logo,read());
api.update(1200,0);
function keys(s) { for(const key of s) api.update(0,key.charCodeAt(0)); }
keys("113n1\r");
const routes=readFileSync("tests/routes.txt","ascii").trim().split(/\r?\n/);
assert.equal(routes.length,101);
for(const [i,route] of routes.entries()) {
  if(i) keys("\x1b1"+(i+1)+"\r");
  api.update(1000,0);
  assert.equal(api.stage(),i+1);
  assert.equal(api.screen(),1);
  read();
  api.update(0,129);
  let d=129;
  for(const key of route) {
    const pos=api.marker();
    if(key===".") {
      api.update(330,0);
      if(api.marker()===pos) d^=1;
    } else {
      if(key!=="J") d=128+"UDLR".indexOf(key);
      api.update(0,d);
    }
  }
  assert.equal(api.marker(),1999,"maze "+(i+1));
  assert.equal(api.screen(),0);
  api.update(1500,0);
  if(i===100) {
    api.update(2000,0);
    assert.equal(api.screen(),0);
    read();
    api.update(3000,0);
  }
  assert.equal(api.screen(),1);
}
console.log("WebAssembly offline page OK, completed all 101 mazes via the input API");
