var page = require('./page.json');
var config = JSON.parse(localStorage.getItem('settings') || '{"auto":true,"curves":true,"lat":46.11,"lon":8.29}');
// Older settings saved coordinates without a preset identifier.
function preset() {
  if (config.auto) return 0;
  for (var i=0;i<page.places.length;i++) {
    if (config.lat===page.places[i][0] && config.lon===page.places[i][1]) return i+1;
  }
  return 0;
}
var generation = 0;
function send(id, retry) {
  if(id !== generation) return;
  Pebble.sendAppMessage({
    Latitude: Math.round(config.lat * 100),
    Longitude: Math.round(config.lon * 100),
    City: preset(),
    Palette: config.palette===undefined ? page.paletteCount : config.palette,
    Wall: config.wall || 0,
    Labels: config.labels===undefined ? 1 : config.labels,
    Centered: config.centered ? 1 : 0,
    Night: config.night===false ? 0 : 1,
    Twelve: config.twelve ? 1 : 0,
    Civil: config.civil ? 1 : 0,
    ShowTime: config.showTime===false ? 0 : 1,
    Curves: config.curves ? 1 : 0
  }, function(){}, function(){
    if(!retry) setTimeout(function(){send(id,true);},2000);
  });
}
function update(push) {
  var id = ++generation;
  if(push) send(id);
  if(!config.auto) return;
  navigator.geolocation.getCurrentPosition(function(p){
    if(id !== generation) return;
    var lat = Math.round(p.coords.latitude * 100)/100;
    var lon = Math.round(p.coords.longitude * 100)/100;
    var moved = lat !== config.lat || lon !== config.lon;
    if(!moved && config.located) return;
    config.lat = lat;
    config.lon = lon;
    config.located = true;
    localStorage.setItem('settings',JSON.stringify(config));
    if(moved) send(id);
  },function(){}, {timeout:15000, maximumAge:1800000});
}
Pebble.addEventListener('ready',function(){update(true);});
Pebble.addEventListener('appmessage',function(){update(false);});
Pebble.addEventListener('showConfiguration',function(){
  var html = page.html.replace('/*CONFIG*/null',JSON.stringify(config));
  Pebble.openURL('data:text/html;charset=utf-8,'+encodeURIComponent(html));
});
Pebble.addEventListener('webviewclosed',function(e){
  if(!e.response || e.response==='CANCELLED') return;
  var v;
  try { v=JSON.parse(decodeURIComponent(e.response)); } catch(err) {return;}
  if(!v || typeof v.auto!=='boolean' || typeof v.curves!=='boolean' ||
    typeof v.lat!=='number' || typeof v.lon!=='number' || Math.abs(v.lat)>90 || Math.abs(v.lon)>180) return;
  if(v.twelve!==undefined && typeof v.twelve!=='boolean') return;
  if(v.civil!==undefined && typeof v.civil!=='boolean') return;
  if(v.showTime!==undefined && typeof v.showTime!=='boolean') return;
  if(v.wall!==undefined && (v.wall!==(v.wall|0) || Math.abs(v.wall)>45)) return;
  if(v.labels!==undefined && [0,1,2].indexOf(v.labels)<0) return;
  if(v.night!==undefined && typeof v.night!=='boolean') return;
  if(v.centered!==undefined && typeof v.centered!=='boolean') return;
  if(v.palette!==undefined && (v.palette!==(v.palette|0) || v.palette<0 || v.palette>page.paletteCount)) return;
  config=v;
  localStorage.setItem('settings',JSON.stringify(v));
  update(true);
});
