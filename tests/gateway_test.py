import os, unittest
from unittest.mock import patch, Mock
os.environ.setdefault('DJANGO_SETTINGS_MODULE','gateway.settings')
import django
django.setup()
from django.test import Client, SimpleTestCase, override_settings
import requests
@override_settings(ALLOWED_HOSTS=['testserver'])
class GatewayTests(SimpleTestCase):
    def test_dashboard(self):
        r=Client().get('/'); self.assertEqual(r.status_code,200); self.assertIn(b'Flightboard',b''.join(r.streaming_content))
    @patch('gateway.urls.requests.get')
    def test_proxy(self,get):
        get.return_value=Mock(status_code=200,content=b'{"status":"success","data":[]}',headers={})
        r=Client().get('/api/flights/nearby?airport=VIDP'); self.assertEqual(r.status_code,200); self.assertEqual(get.call_args.kwargs['params'],[('airport','VIDP')]); self.assertTrue(get.call_args.args[0].endswith('/api/flights/nearby'))
    @patch('gateway.urls.requests.get',side_effect=requests.ConnectionError)
    def test_offline(self,get): self.assertEqual(Client().get('/health').status_code,503)
    def test_invalid(self):
        self.assertEqual(Client().get('/api/nope').status_code,404); self.assertEqual(Client().post('/api/flights').status_code,405)
if __name__=='__main__': unittest.main()
