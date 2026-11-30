"""Run with Python standard library against local or deployed URL. Requires live OpenSky access."""
import sys,json,urllib.request,urllib.error
base=(sys.argv[1] if len(sys.argv)>1 else 'http://localhost:8080').rstrip('/')
def get(path,expected=200):
    try:
        with urllib.request.urlopen(base+path,timeout=60) as r: code=r.status; body=r.read()
    except urllib.error.HTTPError as e: code=e.code; body=e.read()
    assert code==expected,(path,code,body[:300]); print('PASS',path,code); return json.loads(body)
get('/health'); get('/api/health'); get('/api/airports'); get('/api/flights/nearby?airport=INVALID',400); get('/api/flights?limit=0',400); get('/api/missing',404)
get('/api/health?upstream=true')
for route in ['/api/flights?limit=2','/api/flights/airborne?limit=2','/api/flights/stats','/api/flights/country?name=India&limit=2','/api/flights/nearby?airport=VIDP&limit=2','/api/flights/region?minLat=6&maxLat=37&minLon=68&maxLon=98&limit=2','/api/flights/altitude?min=10000&limit=2']:
    body=get(route); assert body['status']=='success' and 'data' in body and 'meta' in body
