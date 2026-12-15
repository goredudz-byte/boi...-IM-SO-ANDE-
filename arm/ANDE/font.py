from PIL import Image,ImageDraw,ImageFont
f=ImageFont.truetype('root/usr/share/fonts/dejavu/DejaVuSansMono.ttf',19)
with open('font.h','w') as out:
 print('static const unsigned short glyph[95][26]={',file=out)
 for i in range(32,127):
  im=Image.new('1',(12,26));ImageDraw.Draw(im).text((0,1),chr(i),font=f,fill=1)
  print('{'+','.join(str(sum(im.getpixel((x,y))<<x for x in range(12))) for y in range(26))+'},',file=out)
 print('};',file=out)
