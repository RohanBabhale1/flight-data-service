#!/bin/bash
set -eu
/app/flight_service & cpp=$!
web=''
cleanup(){ kill "$cpp" ${web:+"$web"} 2>/dev/null || true; wait || true; }
trap cleanup EXIT
trap 'exit 143' TERM INT
for i in $(seq 1 30); do
  if curl -fsS "http://127.0.0.1:${CPP_PORT:-8081}/health" >/dev/null; then break; fi
  kill -0 "$cpp"; sleep 1
done
curl -fsS "http://127.0.0.1:${CPP_PORT:-8081}/health" >/dev/null
gunicorn gateway.wsgi:application --bind "0.0.0.0:${PORT:-10000}" --workers 2 --threads 4 --timeout 60 --access-logfile - & web=$!
wait -n "$cpp" "$web"
