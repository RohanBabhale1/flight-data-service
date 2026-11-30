import os
from pathlib import Path
from django.urls import path, re_path
from django.http import FileResponse, JsonResponse, HttpResponse
import requests
STATIC = Path(__file__).resolve().parent.parent / 'static'
ROUTES = {'health','flights','flights/airborne','flights/stats','flights/country','flights/nearby','flights/region','flights/altitude','airports'}
def serve(request, name='dashboard.html'):
    if name not in {'dashboard.html','app.js','style.css'}:
        return JsonResponse({'status':'error','message':'Not found'},status=404)
    return FileResponse((STATIC/name).open('rb'), content_type={'dashboard.html':'text/html','app.js':'text/javascript','style.css':'text/css'}[name])
def proxy(request, route='health'):
    if request.method != 'GET':
        return JsonResponse({'status':'error','message':'Only GET is supported'},status=405,headers={'Allow':'GET'})
    if route not in ROUTES:
        return JsonResponse({'status':'error','message':'Endpoint not found'},status=404)
    try:
        upstream=requests.get(os.environ.get('CPP_BASE_URL','http://127.0.0.1:8081').rstrip('/')+'/api/'+route,params=[(k,v) for k,values in request.GET.lists() for v in values],timeout=(3,35),allow_redirects=False)
        upstream.json()
        response=HttpResponse(upstream.content,status=upstream.status_code,content_type='application/json')
        if 'Retry-After' in upstream.headers: response['Retry-After']=upstream.headers['Retry-After']
        response['Cache-Control']='no-store'
        return response
    except (requests.RequestException, ValueError):
        return JsonResponse({'status':'error','message':'C++ flight service unavailable'},status=503)
urlpatterns=[path('',serve),path('health',proxy),re_path(r'^api/(?P<route>[^?]+?)/?$',proxy),path('<str:name>',serve)]
