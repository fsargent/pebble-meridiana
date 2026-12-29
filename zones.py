"""Build UTC transitions from the same IANA data for the phone and watch."""
from datetime import datetime, timezone
from zoneinfo import ZoneInfo
import json

cities = [('Domodossola',46.11,8.29,'Europe/Rome'),('London',51.51,-.13,'Europe/London'),
          ('Sydney',-33.87,151.21,'Australia/Sydney')]

def transitions(zone):
    tz = ZoneInfo(zone)
    def offset(t):
        return int(datetime.fromtimestamp(t,tz).utcoffset().total_seconds()/3600)
    start = int(datetime(2024,1,1,tzinfo=timezone.utc).timestamp())
    changes = [[start,offset(start)]]
    for t in range(start+86400,2147483647,86400):
        if offset(t)!=changes[-1][1]:
            hour = next(s for s in range(t-82800,t+1,3600) if offset(s)!=changes[-1][1])
            changes.append([hour,offset(hour)])
    return changes

def generate(write):
    zones = []
    rows = []
    for name,lat,lon,zone in cities:
        times = transitions(zone)
        zones.append(dict(name=name,lat=lat,lon=lon,times=times))
        rows.append('  {'+','.join('{%d,%d}'%tuple(row) for row in times)+'},')
    lengths = [len(z['times']) for z in zones]
    header = ['// Generated from IANA time zones by zones.py',
              'static const uint8_t change_count[] = {' + ','.join(map(str,lengths)) + '};',
              'static const struct {int32_t at; int8_t hours;} changes[][%d] = {' % max(lengths), *rows]
    header.append('};')
    write('src/c/zones.h','\n'.join(header)+'\n')
    return json.dumps(zones,separators=(',',':'))
