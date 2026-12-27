from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import math,random
base=Path(__file__).resolve().parents[1];out=(base/'USER'/'assets.h').open('w',encoding='ascii');print('/* Generated RGB565 landscapes and monochrome glyphs. */',file=out)
def color(h):
 r,g,b=bytes.fromhex(h);return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
def emit(name,typ,data):
 print('static const '+typ+' '+name+'[] = {',file=out)
 for i in range(0,len(data),24):print(','.join(str(x) for x in data[i:i+24])+',',file=out)
 print('};',file=out)
for mode,colors in enumerate([
 '60bfe5 aae6f3 fef4cb 90ced1 609fa5 39877e 276763 214e45 65b559 a6d65b e9e582 368759 195848 fcfabb f5975e',
 '142041 273a68 645988 464e78 303e60 293960 203350 142c40 296460 458474 69a581 204c52 113343 fde099 b992cb',
 '839bbb b6cbd1 e4ded4 8cacaf 668896 4d7681 38666b 2c515a 578e6a 89ad73 c2cf91 397768 255757 e8eed2 d99c82',
 'f1a376 fbd38e ffe6a4 dca775 bd9063 9c764c 816043 614534 b9ae56 d6bc65 ffee99 a38d48 73572f fff3ac f67d45']):
 pal=colors.split();random.seed(37);pic=Image.new('P',(156,122)); pix=pic.load();d=ImageDraw.Draw(pic)
 for y in range(85):
  for x in range(156):
   t=min(2,(y/73)*2);i=int(t);pix[x,y]=i+(t-i>(((0,2),(3,1))[y%2][x%2]+.5)/4)
 for i in range(3):
  for x in range(156):
   y=int(64+i*10+6*math.sin(x/21+3*i)+4*math.sin(x/9+.7*i))
   d.line((x,y,x,94),fill=3+i)
   if i==0 and x%4==0:d.line((x,y-3,x,y),fill=3)
 for x in list(range(-6,56,4))+list(range(100,167,4)):
  y=random.randint(79,88);h=random.randint(7,17)+max(0,18-min(x,156-x))//3
  for j in range(h):
   w=int((j%6)*.45+j*.21);d.line((x-w,y-h+j,x+w,y-h+j),fill=6 if x%3 else 7)
 for x in range(156):
  y=82+round(3*math.sin(x/19));d.line((x,y,x,121),fill=8);d.line((x,y,x,y+4),fill=9);d.point((x,y),fill=10)
 for j in range(225):
  x,y=random.randint(0,155),random.randint(87,121);d.line((x,y,x+random.randint(0,3),y),fill=random.choice((9,11,11)))
 for x in range(0,156,2):
  y=119-round(9*abs((x-78)/78)**4)-random.randint(0,4);d.ellipse((x-5,y,x+6,y+10),fill=11);d.line((x,y+3,x+2,122),fill=12)
 for x,y in [(7,99),(11,109),(22,93),(34,104),(119,108),(133,95),(146,105),(153,98),(40,114),(108,115)]:
  d.line((x,y,x,y+5),fill=12); d.line((x-2,y,x+2,y),fill=13 if x%2 else 14);d.line((x,y-2,x,y+2),fill=13 if x%2 else 14);d.point((x,y),fill=7)
 if mode==1:
  for i in range(36):d.point((random.randint(2,154),random.randint(4,55)),fill=13)
 emit('bg'+str(mode),'uint16_t',[color(pal[v]) for v in (pic.get_flattened_data() if hasattr(pic,"get_flattened_data") else pic.getdata())])
phrases={'title':'一盆晴雨','sun':'向日葵','cactus':'仙人掌','sakura':'樱花树','bud':'含苞','leaf':'展叶','seed':'幼苗','bloom':'开花','wilt':'萎蔫','live':'实测','demo':'演示','warm':'舒适','hot':'高温','cold':'低温','dry':'干燥','wet':'潮湿','need':'缺水','no':'等待读数','temp':'温度','hum':'湿度','grow':'生长','water':'水分','feed':'施肥','saved':'已保存','savefail':'保存失败','rain':'浇水啦','fed':'已施肥','wait':'肥效中','sown':'重新播种','chart':'温湿度趋势','empty':'等待有效样本','mode':'切换模式','next':'切换植物','prev':'上一种','day':'白天','night':'夜晚','auto':'自动','k0':'浇水','k1':'曲线','k2':'演示','up':'保存','weather':'天气','seedbtn':'播种','back':'返回','long':'长按','help':'按键说明','network':'网页','netwait':'正在连接网口','neterr':'请接网线后重试','netok':'网页已开启','off':'未开启','switch':'换植物','clock':'昼夜','actions':'操作指南','rem':'遥控器','hist':'趋势','offline':'检查传感器','sensor':'传感器离线','growtip':'生长值','watered':'浇水成功','hold':'长按换植物','fert':'肥料','remote':'遥控','on':'开','net':'联网','fixed':'每三秒采样','speed':'加速演示','latest':'最新','res':'恢复实测','nightbtn':'切昼夜','panel':'图表','key':'按键','demohelp':'演示模式下切天气','simple':'短按','how':'指南','sim':'模拟天气','tip':'触摸浇水','temp1':'气温','air':'空气湿度'}
phrases.update({'sensorPage':'感应','flip':'翻转','vision':'隔空花园','camera':'镜头','all':'双通道','near':'近距','camOnly':'仅镜头','apOnly':'仅近距','pause':'已暂停','palm':'张掌浇水','wave':'横挥换植物','level':'校准','adjust':'切换','motion':'倾斜','shake':'摇一摇','cal':'请静置并移开手','hand':'手指','toCam':'看镜头','left':'左挥','right':'右挥','open':'张掌','holdFeed':'停留施肥','shortWater':'靠近浇水','steady':'请保持静止'})
font=ImageFont.truetype('C:/Windows/Fonts/msyhbd.ttc',15); digits=ImageFont.truetype('C:/Windows/Fonts/consolab.ttf',17)
def glyph(c,f,w):
 im=Image.new('L',(w,18));d=ImageDraw.Draw(im); d.text((w/2,8),c,font=f,anchor='mm',fill=255);return [sum((im.getpixel((x,y))>=96)<<x for x in range(w)) for y in range(18)]
cs=sorted(set(''.join(phrases.values())));emit('cn_font','uint16_t',[z for c in cs for z in glyph(c,font,16)]);emit('eng_font','uint16_t',[z for i in range(32,127) for z in glyph(chr(i),digits,10)])
for k,v in phrases.items():print('#define Z_'+k+' "'+''.join('\\%03o'%(cs.index(c)+1) for c in v)+'"',file=out)
out.close()
