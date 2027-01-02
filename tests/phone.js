// Exercise the companion with a delayed GPS callback and a settings round trip.
const assert = require('node:assert/strict');
const events={}, storage={}, messages=[];
let locate, page;
global.localStorage={getItem:k=>storage[k],setItem:(k,v)=>storage[k]=v};
Object.defineProperty(global,'navigator',{value:{geolocation:{getCurrentPosition:cb=>locate=cb}}});
global.Pebble={
  addEventListener:(event,callback)=>events[event]=callback,
  sendAppMessage:m=>messages.push(m),
  openURL:url=>page=decodeURIComponent(url.split(',').slice(1).join(','))
};
require('../src/pkjs/index');
events.ready();
assert.deepEqual(messages.at(-1),{Latitude:4611,Longitude:829,Curves:1,City:0,Palette:3,Twelve:0,Civil:0,ShowTime:1,Wall:0,Labels:1,Centered:0,Night:1});
const manual={auto:false,lat:-33.87,lon:151.21,curves:false,showTime:false,wall:-32,labels:0,centered:true,night:false,twelve:true,civil:true,palette:2};
const save=value=>events.webviewclosed({response:encodeURIComponent(JSON.stringify(value))});
save(manual);
locate({coords:{latitude:20,longitude:10}});
events.appmessage();
assert.deepEqual(messages.at(-1),{Latitude:-3387,Longitude:15121,Curves:0,City:3,ShowTime:0,Wall:-32,Labels:0,Centered:1,Night:0,Twelve:1,Civil:1,Palette:2});
events.showConfiguration();
assert(page.includes('const config='+JSON.stringify(manual)));
assert(!page.includes('/*GLYPHS*/'));
save({...manual,twelve:1});
save({...manual,civil:1});
save({...manual,lat:91});
save({...manual,wall:46});
save({...manual,palette:4});
save({...manual,palette:-1});
save({...manual,centered:2});
save({...manual,labels:3});
save({...manual,night:1});
assert.deepEqual(JSON.parse(storage.settings),manual);
save({...manual,auto:true});
locate({coords:{latitude:51.507,longitude:-.127}});
assert.deepEqual(messages.at(-1),{Latitude:5151,Longitude:-13,Curves:0,City:0,ShowTime:0,Wall:-32,Labels:0,Centered:1,Night:0,Twelve:1,Civil:1,Palette:2});
// A periodic refresh without a move must not send a duplicate packet.
const beforeRefresh = messages.length;
events.appmessage();
assert.equal(messages.length, beforeRefresh);
locate({coords:{latitude:51.507,longitude:-.127}});
assert.equal(messages.length, beforeRefresh);

save({...manual,palette:0});
assert.equal(messages.at(-1).Palette,0);
save({...manual,palette:3});
assert.equal(messages.at(-1).Palette,3);
assert.equal(JSON.parse(storage.settings).palette,3);
