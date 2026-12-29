// The same UTC transition table is compiled into the PBW. Using a synthetic
// UTC date for wall-clock fields keeps the host's time zone out of presets.
const cities=/*CITIES*/;
function cityIndex(lat,lon){
  return cities.findIndex(c=>c.lat===lat && c.lon===lon)+1;
}
function wallTime(instant,city){
  let minutes=-instant.getTimezoneOffset();
  if(city){
    minutes=0;
    for(const [at,hours] of cities[city-1].times){
      if(at*1000>instant.getTime())break;
      minutes=hours*60;
    }
  }
  return new Date(instant.getTime()+minutes*60000);
}
function instantAt(wall,city){
  if(!city)return new Date(wall.getUTCFullYear(),wall.getUTCMonth(),wall.getUTCDate(),wall.getUTCHours(),wall.getUTCMinutes());
  // Choose the first occurrence of a repeated hour. Advance past a spring gap.
  let best=null, gap=Infinity;
  for(const offset of new Set(cities[city-1].times.map(t=>t[1]))){
    const candidate=new Date(wall.getTime()-offset*3600000);
    const delta=wallTime(candidate,city)-wall;
    if(delta===0 && (!best || gap>0 || candidate<best)) {best=candidate;gap=0}
    if(delta>0 && delta<gap){best=candidate;gap=delta}
  }
  return best;
}
