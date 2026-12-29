// Mirror the fixed-point PBLKit drawing in 260 design units.
function paint(lat,active,h,tangent,lit,minutes,west,night,civil,scheme) {
  const canvas=$('dial'), model=$('model').value, round=model==='gabbro', mono=model==='flint';
  const aspect=round?1:mono?168/144:228/200;
  const tone=k=>mono?(k==='paper'?'#fff':'#000'):'#'+scheme[k];
  const ink=tone('ink'),rule=tone('rule'),accent=tone('accent'),gold=tone('sun');
  const paper=tone('paper'),sign=tone('sign'),trim=tone('trim'),hand=tone('hand');
  const height=Math.round(canvas.width*aspect);
  if(canvas.height!==height)canvas.height=height;
  canvas.style.borderRadius=round?'50%':'4%';
  canvas.style.width=round?'min(76vw,330px)':'min(66vw,280px)';
  ctx.setTransform(4,0,0,4*aspect,520,0);
  ctx.fillStyle=paper;ctx.fillRect(-130,0,260,260);
  ctx.lineCap='round';
  function line(a,b,w,color){
    ctx.beginPath();ctx.moveTo(...a);ctx.lineTo(...b);ctx.lineWidth=w;ctx.strokeStyle=color;ctx.stroke();
  }
  function disc([x,y],r,color){
    ctx.beginPath();ctx.ellipse(x,y,r,r/aspect,0,0,2*Math.PI);ctx.fillStyle=color;ctx.fill();
  }
  function glyph(n,x,y,size,color){
    ctx.beginPath();
    for(const path of glyphs[n]){
      path.forEach(([u,v],i)=>ctx[i?'lineTo':'moveTo'](x+u*size/224,y+v*size/(224*aspect)));
      ctx.closePath();
    }
    ctx.fillStyle=color;ctx.fill('evenodd');
  }
  for(const [m,w,c] of [[3,2.1,trim],[8,1,rule]]){
    const r=130-m-w/2;
    ctx.beginPath();
    if(round)ctx.arc(0,130,r,0,2*Math.PI);
    else if(ctx.roundRect)ctx.roundRect(-r,130-r,r*2,r*2,6);
    else ctx.rect(-r,130-r,r*2,r*2);
    ctx.lineWidth=w;ctx.strokeStyle=c;ctx.stroke();
  }
  let k=Math.max(.3,cos(lat)),q=Math.min(.96,Math.max(.65,k/Math.max(.01,Math.abs(sin(lat)))));
  const side=lat<0?-1:1, tilt=side*sin(west)/cos(west);
  let shear=Math.abs(sin(lat))*tilt,slope=q*tilt;
  // Use the current solar hour as the origin of the magnified chart.
  const centered=+$('centered').value===1;
  const twelve=!!+$('twelve').value;
  const reverse=(night||civil)&&cos(h)+shear*sin(h)<0;
  const angle=h+(reverse?180:0), target=reverse?-tangent:tangent;
  const hour=12+side*h/15;
  const nearest=Math.round(hour);
  let depth=90;
  if(centered){
    const turn=sin(angle);
    k=1.35+.7*k;shear=.34*shear-.25*turn;slope=.36*slope+.16*turn;
    q*=.78;depth=90*(1-q*target);
  }
  function project(a,t){
    const x=k*sin(a),y=cos(a)+shear*sin(a),len=Math.hypot(x,y),dy=y/len;
    let limit=(90*dy+Math.sqrt(736+8100*dy*dy))/len;
    if(y*limit>164)limit=164/y;
    const denom=y+slope*x-q*t;
    const u=denom>0?Math.min(limit,depth/denom):limit;
    return [x*u,40+y*u];
  }
  const major=centered?3:5;
  for(let i=-major;i<=major;i++){
    const a=centered?side*(nearest+i-hour)*15:i*15;
    const start=project(a,-.43355), end=project(a,.43355);
    if(Math.hypot(start[0]-end[0],start[1]-end[1])>.2)
      line(start,end,(centered?(nearest+i)%12===0:i===0)?1.65:1.1,tone('hour'));
  }
  if($('curves').checked){
    for(let i=-3;i<=3;i++){
      const sd=.39778*sin(30*i),t=sd/Math.sqrt(1-sd*sd),b=q*t,d=1-b*b;

      ctx.beginPath();
      let drawing=false;
      for(let j=-188;j<=188;j++){
        const x=j/2,u=x/k,a=depth-slope*x-shear*u;
        const y=shear*u+(a+b*Math.sqrt(a*a+d*u*u))/d;
        if((t<0 && y-shear*u<Math.abs(u)*.267949)||y<20||y>164||x*x+(y-90)**2>94*94){drawing=false;continue}
        ctx[drawing?'lineTo':'moveTo'](x,40+y);drawing=true;
      }
      ctx.lineWidth=i?(model==='emery'?1.625:1.15):1.95;ctx.strokeStyle=i?rule:accent;ctx.stroke();
    }
  }
  const step=centered?12:4;
  for(let i=-major*step;i<=major*step;i++){
    const full=i%step===0;
    if(full&&!centered)continue;
    const a=centered?side*(nearest+i/step-hour)*15:i*15/step;
    const t=centered?target:0;
    const p=project(a,t);
    if(Math.abs(p[0])>90||p[1]<66||p[1]>199||
       p[0]**2+(p[1]-130)**2>90**2)continue;
    const r=centered?(full?7:i%3?1.7:4.5):(i%2?2.5:4);
    const dx=p[0],dy=p[1]-40,len=Math.hypot(dx,dy);
    line([dx-dx*r/len,p[1]-dy*r/len],[dx+dx*r/len,p[1]+dy*r/len],full?1.9:i%3&&centered?1:1.35,ink);
  }
  const positions=[[-108,0],[-99,42],[-77,76],[-38,100],[77,76],[99,42],[108,0],[98,-44],[72,-79],[-38,-100],[-72,-79],[-98,-44]];
  for(let n=0;n<12;n++){
    const [x,y]=positions[lat<0?(n+6)%12:n];
    glyph(n,x,130+y,n===active?22:19,n===active?accent:sign);
    if(n===active)disc([x,130+y+13/aspect],1.8,accent);
  }
  if($('showTime').checked){
    const hour=Math.floor(minutes/60);
    const digits=formatTime(minutes).split(' ')[0].replace(':','').padStart(4,' ');
    const shift=twelve?(digits[0]===' '?-12:-7):0;
    [...digits].forEach((digit,i)=>{
      if(digit!==' ')glyph(23+Number(digit),[-14,-3,12,23][i]+shift,232,14,ink);
    });
    disc([4.5+shift,229],1.3,ink);disc([4.5+shift,235],1.3,ink);
    if(twelve){
      ctx.fillStyle=ink;
      const rows=hour<12?[0x112,0x1b5,0x157,0x115,0x115]:[0x117,0x1b5,0x157,0x111,0x111];
      const unit=round?2:mono?260/144:260/200;
      rows.forEach((row,r)=>{
        for(let b=0;b<9;b++)if(row&(1<<b))ctx.fillRect(24+b*unit,232+(r-2.5)*unit/aspect,unit,unit/aspect);
      });
    }
  }
  const letters=[12,13,14,15,16,12,14,17,18,19,17,20];
  letters.forEach((n,i)=>glyph(n,[-46,-39,-32,-24,-16,-8,5,13,22,31,40,49][i],214,9.2,sign));
  const pin=[0,40];
  if(lit){
    const tip=centered?[0,130]:project(angle,target);
    line(pin,tip,centered?1.7:4.2,hand);disc(tip,centered?5.5:4.7,hand);disc(tip,centered?3.2:2.3,mono?paper:gold);
    const polar=(a,r)=>[r*sin(a),40-r*cos(a)/aspect];
    for(let i=0;i<16;i++){
      const a=i*22.5;
      ctx.beginPath();ctx.moveTo(...polar(a-8,8));ctx.lineTo(...polar(a,i%2?14:21));
      ctx.lineTo(...polar(a+8,8));ctx.fillStyle=gold;ctx.fill();
    }
    disc(pin,9.5,trim);disc(pin,8,mono?paper:gold);disc(pin,3,'#000');
  }else{
    if(night){
      const tip=centered?[0,130]:project(angle,target);
      const section=f=>[tip[0]*f,40+(tip[1]-40)*f];
      for(let j=0;j<12;j++)line(section(j/12),section((2*j+1)/24),2.2,hand);
      disc(tip,4.5,hand);disc(tip,2.6,paper);
    }
    if(centered&&!night){disc([0,130],4.5,ink);disc([0,130],2.6,paper)}
    disc(pin,12,ink);disc([4,37],10.8,paper);disc([8,37],2,gold);
  }
  const labels=+$('labels').value;
  if(labels===2)return;
  function label(n,x,y){
    n=(n+24)%24;
    if(twelve)n=n%12||12;
    ctx.fillStyle=paper;ctx.fillRect(x-12,y-7,24,14);
    if(labels===1){
      if(!twelve||n>=10)glyph(23+Math.floor(n/10),x-5,y,12,ink);
      glyph(23+n%10,twelve&&n<10?x:x+5,y,12,ink);
    }else{
      const roman=!centered&&!reverse&&n===15?'XV':!centered&&!reverse&&n===14?'XIV':
        ['XII','I','II','III','IV','V','VI','VII','VIII','IX','X','XI'][n%12];
      const width=[...roman].reduce((w,c)=>w+(c==='I'?6:12),0);
      const unit=Math.min(1,24/width);
      let cursor=-width/2;
      for(const c of roman){
        const w=c==='I'?6:12;
        glyph(c==='I'?13:c==='X'?21:22,x+(cursor+w/2)*unit,y,12*unit,ink);
        cursor+=w;
      }
    }
  }
  if(centered){
    const placed=[];
    for(const i of [0,-1,1,-2,2,-3,3]){
      const a=side*(nearest+i-hour)*15;
      const [px,y]=project(a,target);
      if(px*px+(y-130)**2>87**2||y<91||y>177)continue;
      const x=px*(1-20/(y-40));
      if(placed.some(u=>Math.abs(x-u)<25))continue;
      placed.push(x);
      label(nearest+i,x,y-20);
    }
  }else{
    for(const i of [-1,0,1]){
      let delta=i*3,anchor=project(side*delta*15,-.43355);
      const end=project(side*delta*15,.43355);
      if(i && (anchor[1]<82 || end[1]-anchor[1]<6)){
        delta=i*2;anchor=project(side*delta*15,-.43355);
      }
      const x=i?side*i*Math.min(72,Math.max(27,side*i*anchor[0])):0;
      label((reverse?0:12)+delta,x,Math.max(69,Math.min(132,anchor[1]-13)));
    }
  }
}
