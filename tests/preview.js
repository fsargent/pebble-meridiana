// Run the generated settings script with a recording canvas.
const assert = require('node:assert/strict');
const vm = require('node:vm');
const {html} = require('../src/pkjs/page.json');
const nodes = {}, tips = [];
let paper;
const ctx = new Proxy({fillRect(x,y,w){if(w===260)paper=this.fillStyle},ellipse:(x,y,r)=>{if(r===4.5)tips.push([x,y])}},
  {get:(obj,k)=>obj[k] || (()=>{})});
function element(){
  return {style:{},children:[],parentNode:{},getContext:()=>ctx,append(){},setAttribute(){},
    appendChild(child){this.children.push(child)},reportValidity:()=>true};
}
const get=id=>nodes[id] ||= element();
const env={setTimeout:()=>1,clearTimeout(){},document:{getElementById:get,createElement:element,addEventListener(){}},location:{}};
const config={auto:false,lat:51.51,lon:-.13,twelve:true,civil:true,curves:true};
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0]
  .replace('/*CONFIG*/null',JSON.stringify(config)),env);
get('day').value=355;
get('clock').value=1008;
env.draw();
assert.equal(get('timeLabel').textContent,'4:48 PM');
assert.match(get('readout').textContent,/4:48 PM civil .*Night shadow/);
const [x,y]=tips.at(-1);
assert(x>25 && y>40);
get('civil').value=0;
env.draw();
assert.match(get('readout').textContent,/solar/);
assert.notDeepEqual(tips.at(-1),[x,y]);
assert.equal(env.formatTime(0),'12:00 AM');
assert.equal(env.formatTime(720),'12:00 PM');
get('twelve').value=0;
assert.equal(env.formatTime(0),'00:00');
assert.equal(env.formatTime(1008),'16:48');
get('save').onclick();
const saved=JSON.parse(decodeURIComponent(env.location.href.split('#')[1]));
assert.equal(saved.twelve,false);
assert.equal(saved.civil,false);

// Sunrise and sunset change the paint even when the night pointer is hidden.
get('night').checked=false;
env.draw(); // No palette saved, so Auto is selected.
assert.equal(paper,'#000');
get('midday').onclick();
assert.equal(paper,'#fff');
get('midnight').onclick();
assert.equal(paper,'#000');
get('save').onclick();
assert.equal(JSON.parse(decodeURIComponent(env.location.href.split('#')[1])).palette,3);
get('themes').children[0].onclick();
assert.equal(paper,'#fff');
get('themes').children[1].onclick();
get('midday').onclick();
assert.equal(paper,'#000');
