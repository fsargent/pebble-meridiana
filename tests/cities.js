const assert=require('node:assert/strict');
const html=require('../src/pkjs/page.json').html;
const code=html.slice(html.indexOf('const cities='),html.indexOf('let year='));
const {cityIndex,instantAt,wallTime}=Function(code+';return {cityIndex,instantAt,wallTime}')();
const syd=cityIndex(-33.87,151.21);
assert.equal(syd,3);
const instant=wall=>instantAt(new Date(wall+'Z'),syd).toISOString();
assert.equal(instant('2026-12-21T12:00'),'2026-12-21T01:00:00.000Z');
assert.equal(instant('2026-06-21T12:00'),'2026-06-21T02:00:00.000Z');
assert.equal(instant('2026-01-01T00:30'),'2025-12-31T13:30:00.000Z');
assert.equal(instant('2026-10-04T02:30'),'2026-10-03T16:30:00.000Z');
assert.equal(instant('2026-04-05T02:30'),'2026-04-04T15:30:00.000Z');
for(const [i,zone] of ['Europe/Rome','Europe/London','Australia/Sydney'].entries()){
  const formatter=new Intl.DateTimeFormat('en-GB',{timeZone:zone,hour:'2-digit',minute:'2-digit'});
  for(let day=0;day<366;day++){
    const d=new Date(Date.UTC(2026,0,1+day,15,30));
    assert.equal(wallTime(d,i+1).toISOString().slice(11,16),formatter.format(d));
  }
}
