"""Wake a USB-connected DreadPager and hold off automatic deep sleep briefly."""
import argparse,time,sys
import serial

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--port',required=True,help='The verified Pager COM/serial port')
 p.add_argument('--hold-seconds',type=int,default=120,help='0 releases; maximum 900; RAM only')
 a=p.parse_args()
 if not 0<=a.hold_seconds<=900:p.error('hold-seconds must be 0–900')
 s=serial.Serial();s.port=a.port;s.baudrate=115200;s.timeout=.2;s.dtr=False;s.rts=False
 try:s.open()
 except serial.SerialException:
  print('Pager USB is unavailable. A device in deep sleep needs its wake button; this command cannot reach it.',file=sys.stderr)
  return 2
 try:
  s.reset_input_buffer();s.write((':wake '+str(a.hold_seconds)+'\n').encode())
  end=time.monotonic()+5;reply=bytearray()
  while time.monotonic()<end:
   reply.extend(s.read(s.in_waiting or 1))
   for line in reply.decode(errors='replace').splitlines():
    marker=line.find('USB_WAKE ')
    if marker>=0:
     line=line[marker:];print(line);return 0 if 'rejected=' not in line else 1
  print('No wake acknowledgment. Check the port and firmware version.',file=sys.stderr);return 1
 finally:s.close()

if __name__=='__main__':raise SystemExit(main())
