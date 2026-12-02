"""Import a previously obtained CelesTrak ISS CSV over USB, without a new request.

Usage: python tools/import_orbit.py --port COMx --file your-iss-data.csv

Requires pyserial. Import is validated on the Pager before replacing its cache.

"""

import argparse,time

from pathlib import Path

import serial

p=argparse.ArgumentParser();p.add_argument('--port',required=True);p.add_argument('--file',required=True);a=p.parse_args()

data=Path(a.file).read_bytes()

if not 1<=len(data)<=4096:raise SystemExit('Orbit file must be 1–4096 bytes.')

s=serial.Serial();s.port=a.port;s.baudrate=115200;s.timeout=.2;s.dtr=False;s.rts=False;s.open()

def command(text,expected,seconds=10):

 s.reset_input_buffer();s.write((':'+text+'\n').encode());received=b'';end=time.monotonic()+seconds

 while time.monotonic()<end:

  received+=s.read(s.in_waiting or 1)

  if expected in received:return

 print(received.decode(errors='replace'));raise SystemExit('Pager did not confirm '+text.split()[0])

try:

 command('space-status',b'SPACE view=')

 command('space-import-begin',b'SPACE_IMPORT ready')

 for at in range(0,len(data),40):command('space-import-add '+data[at:at+40].hex(),b'SPACE_IMPORT chunk')

 command('space-import-end',b'SPACE_IMPORT ok=1',8)

 print('Validated ISS orbit cache imported; no network request made.')

finally:s.close()

