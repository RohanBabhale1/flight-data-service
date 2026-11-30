import os
SECRET_KEY = os.environ.get('DJANGO_SECRET_KEY', 'local-development-only-not-for-production')
DEBUG = False
ALLOWED_HOSTS = ['localhost', '127.0.0.1', '[::1]']
if os.environ.get('RENDER_EXTERNAL_HOSTNAME'):
    ALLOWED_HOSTS.append(os.environ['RENDER_EXTERNAL_HOSTNAME'])
ALLOWED_HOSTS += [x.strip() for x in os.environ.get('DJANGO_ALLOWED_HOSTS', '').split(',') if x.strip()]
ROOT_URLCONF = 'gateway.urls'
MIDDLEWARE = ['django.middleware.security.SecurityMiddleware']
INSTALLED_APPS = []
SECURE_PROXY_SSL_HEADER = ('HTTP_X_FORWARDED_PROTO', 'https')
