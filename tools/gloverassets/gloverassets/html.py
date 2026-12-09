"""index.html (the gallery) and viewer.html (a WebGL2 model viewer).

Both open straight from disk. The viewer loads its data through <script>
tags and takes textures as data: URIs, because browsers refuse file:// images
to WebGL.
"""
import html as _h
import json
import os

CSS = """
body{background:#16161c;color:#ddd;font:14px/1.4 system-ui,sans-serif;margin:0}
header{padding:16px 24px;background:#22222c;position:sticky;top:0;z-index:2}
header a{color:#9cf;margin-right:16px;text-decoration:none}
h1{margin:0 0 6px;font-size:20px} h2{margin:28px 24px 8px} main{padding-bottom:40px}
details{margin:6px 24px;background:#1e1e26;border-radius:6px;padding:6px 12px}
summary{cursor:pointer;font-weight:600;padding:4px 0} summary small{color:#888;font-weight:400}
.grid{display:flex;flex-wrap:wrap;gap:10px;padding:8px 0}
figure{margin:0;width:132px;text-align:center;font-size:11px;color:#aaa}
figure img{image-rendering:pixelated;max-width:128px;max-height:128px;min-width:32px;
 background:repeating-conic-gradient(#444 0 25%,#333 0 50%) 0 0/16px 16px}
figure b{display:block;color:#ddd;word-break:break-all}
table{border-collapse:collapse;margin:6px 0} td,th{padding:3px 10px;text-align:left;border-bottom:1px solid #2c2c36}
a{color:#9cf} code{color:#fc9} .muted{color:#888}
ul.models{columns:4 220px;margin:6px 0;padding-left:18px} ul.models li{break-inside:avoid}
"""


def _e(s):
    return _h.escape(str(s))


def _index(summary):
    nt = sum(len(b["items"]) for b in summary["textures"])
    nm = sum(len(b["items"]) for b in summary["models"])
    ns = sum(len(b["items"]) for b in summary["sounds"])
    out = ["<!doctype html><meta charset=utf-8><title>Glover assets</title><style>%s</style>" % CSS,
           "<header><h1>Glover (USA) &mdash; assets</h1>",
           "<a href=#textures>Textures (%d)</a><a href=#models>Models (%d)</a>"
           "<a href=#sounds>Sounds (%d)</a><a href=#files>Other files</a>"
           "<a href=viewer.html>3D viewer</a></header><main>" % (nt, nm, ns)]

    out.append("<h2 id=textures>Textures</h2>")
    for b in summary["textures"]:
        out.append("<details><summary>%s <small>%d textures</small></summary><div class=grid>"
                   % (_e(b["bank"]), len(b["items"])))
        for t in b["items"]:
            src = "textures/%s/%s" % (b["bank"], t["file"])
            title = "%s %dx%d %s" % (t["id"], t["width"], t["height"], t["kind"])
            if "palette_cycle" in t:
                title += " (palette cycling)"
            out.append('<figure><a href="%s"><img loading=lazy src="%s" title="%s" width=%d></a>'
                       "<b>%s</b>%dx%d %s</figure>"
                       % (_e(src), _e(src), _e(title), max(32, min(128, t["width"] * 2)),
                          _e(t.get("name", t["id"])), t["width"], t["height"], t["kind"]))
        out.append("</div></details>")

    out.append("<h2 id=models>Models</h2><p style='margin:0 24px' class=muted>Each link opens "
               "the 3D viewer; <code>.obj</code> files (with <code>.mtl</code> and textures) "
               "open in Blender and most 3D tools.</p>")
    for b in summary["models"]:
        out.append("<details><summary>%s <small>%d objects</small></summary><ul class=models>"
                   % (_e(b["bank"]), len(b["items"])))
        for o in b["items"]:
            label = o.get("name", o["node"])
            out.append('<li><a href="viewer.html#%s/%s">%s</a> <span class=muted>%d tris</span> '
                       '<a class=muted href="models/%s/%s.obj">obj</a>'
                       % (_e(b["bank"]), _e(o["file"]), _e(label), o["triangles"],
                          _e(b["bank"]), _e(o["file"])))
        out.append("</ul></details>")

    out.append("<h2 id=sounds>Sounds</h2><p style='margin:0 24px' class=muted>The banks hold "
               "no sample rates (the driver's instrument data does), so every WAV is written "
               "at the same rate; pitch may be off.</p>")
    for b in summary["sounds"]:
        out.append("<details><summary>%s <small>%s, %d samples at %d Hz</small></summary><table>"
                   "<tr><th>#<th><th>length<th>loop" % (_e(b["bank"]), _e(b["wavetable"]),
                                                        len(b["items"]), b["rate"]))
        for w in b["items"]:
            src = "sounds/%s/%s" % (b["bank"], w["file"])
            loop = w.get("loop")
            out.append('<tr><td>%d<td><audio controls preload=none src="%s"></audio>'
                       "<td>%.2fs<td>%s" % (w["index"], _e(src), w["samples"] / b["rate"],
                                            "%(start)d-%(end)d" % loop if loop else ""))
        out.append("</table></details>")

    out.append("<h2 id=files>Other files</h2><p style='margin:0 24px' class=muted>Formats not "
               "converted: songs are the driver's own sequence format, landscapes are level "
               "scripts, reckeys are recorded pad input for the demos.</p><details open>"
               "<summary>by ROM offset</summary><table><tr><th>ROM<th>kind<th>file")
    for f in summary["files"]:
        links = " ".join('<a href="%s">%s</a>' % (_e(p), _e(p.rsplit("/", 1)[-1]))
                         for p in f["paths"])
        out.append("<tr><td><code>0x%06X</code><td>%s<td>%s" % (f["start"], _e(f["kind"]), links))
    out.append("</table></details></main>")
    return "\n".join(out)


VIEWER = r"""<!doctype html><meta charset=utf-8><title>Glover model viewer</title>
<style>
html,body{margin:0;height:100%;background:#16161c;color:#ddd;font:13px system-ui,sans-serif}
#side{position:absolute;left:0;top:0;bottom:0;width:280px;display:flex;flex-direction:column;background:#1e1e26}
#side select,#side input{margin:8px;background:#2a2a34;color:#ddd;border:1px solid #444;padding:4px}
#list{flex:1;overflow:auto;margin:0;padding:0 8px 8px;list-style:none}
#list li{padding:2px 4px;cursor:pointer;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#list li:hover{background:#2c2c38} #list li.on{background:#3a4a6a}
#c{position:absolute;left:280px;top:0;right:0;bottom:0;width:calc(100% - 280px);height:100%}
#info{position:absolute;left:292px;top:8px;pointer-events:none;text-shadow:0 1px 2px #000}
a{color:#9cf}
</style>
<div id=side><a href="index.html" style="margin:8px">&larr; gallery</a>
<select id=bank></select><input id=filter placeholder="filter"><ul id=list></ul></div>
<canvas id=c></canvas><div id=info>drag to rotate, wheel to zoom, right-drag to pan</div>
<script>
var INDEX = __INDEX__;
var GLOVER = {texData:{}, loaded:{}, cur:null,
  textures:function(bank, map){ for (var k in map) this.texData[bank+'/'+k]=map[k]; this.loaded[bank]=true; this._go(); },
  model:function(m){ this.cur=m; this._go(); },
  _go:function(){ var m=this.cur; if(!m) return;
    for (var i=0;i<m.banks.length;i++){ var b=m.banks[i];
      if(!this.loaded[b]){ if(!this.loaded[b+'?']){ this.loaded[b+'?']=1; load('viewer/textures/'+b+'.js'); } return; } }
    show(m); }
};
function load(src){ var s=document.createElement('script'); s.src=src; document.body.appendChild(s); }
var cv=document.getElementById('c'), gl=cv.getContext('webgl2',{antialias:true});
if(!gl) document.getElementById('info').textContent='This viewer needs WebGL2.';
var VS='#version 300 es\nin vec3 p;in vec2 t;in vec4 c;in vec3 n;uniform mat4 M;out vec2 vt;out vec4 vc;out float vs;'+
 'void main(){gl_Position=M*vec4(p,1.0);vt=t;vc=c;float l=length(n);'+
 'vs=l<0.01?1.0:0.45+0.6*max(dot(n/l,normalize(vec3(0.3,0.8,0.5))),0.0);}';
var FS='#version 300 es\nprecision mediump float;in vec2 vt;in vec4 vc;in float vs;uniform sampler2D T;uniform int H;out vec4 o;'+
 'void main(){vec4 k=vec4(vc.rgb,1.0);if(H==1){vec4 x=texture(T,vt);if(x.a<0.5)discard;k*=x;}o=vec4(k.rgb*vs,1.0);}';
function sh(t,s){var x=gl.createShader(t);gl.shaderSource(x,s);gl.compileShader(x);return x;}
var P=gl.createProgram();gl.attachShader(P,sh(gl.VERTEX_SHADER,VS));gl.attachShader(P,sh(gl.FRAGMENT_SHADER,FS));gl.linkProgram(P);
var A={p:gl.getAttribLocation(P,'p'),t:gl.getAttribLocation(P,'t'),c:gl.getAttribLocation(P,'c'),n:gl.getAttribLocation(P,'n')};
var U={M:gl.getUniformLocation(P,'M'),T:gl.getUniformLocation(P,'T'),H:gl.getUniformLocation(P,'H')};
var draws=[], center=[0,0,0], radius=1, yaw=0.6, pitch=0.35, dist=3, pan=[0,0], texCache={};
function buf(data,T){var b=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,b);gl.bufferData(gl.ARRAY_BUFFER,new T(data),gl.STATIC_DRAW);return b;}
function tex(key){ if(texCache[key]) return texCache[key];
  var t=gl.createTexture(), img=new Image(); gl.bindTexture(gl.TEXTURE_2D,t);
  gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,1,1,0,gl.RGBA,gl.UNSIGNED_BYTE,new Uint8Array([255,0,255,255]));
  img.onload=function(){gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,img);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.REPEAT);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.REPEAT);draw();};
  img.src=GLOVER.texData[key]; return texCache[key]=t; }
function show(m){
  draws.forEach(function(d){[d.p,d.t,d.c,d.n].forEach(function(b){gl.deleteBuffer(b);});}); draws=[];
  var mn=[1e30,1e30,1e30], mx=[-1e30,-1e30,-1e30], tris=0;
  m.groups.forEach(function(g){ for(var i=0;i<g.pos.length;i++){var k=i%3;mn[k]=Math.min(mn[k],g.pos[i]);mx[k]=Math.max(mx[k],g.pos[i]);}
    tris+=g.pos.length/9;
    draws.push({p:buf(g.pos,Float32Array),t:buf(g.uv,Float32Array),c:buf(g.col,Uint8Array),n:buf(g.nrm,Float32Array),
      count:g.pos.length/3, tex:g.tex&&GLOVER.texData[g.tex]?tex(g.tex):null}); });
  center=[0,1,2].map(function(k){return tris?(mn[k]+mx[k])/2:0;});
  radius=tris?Math.max(1e-3,Math.hypot(mx[0]-mn[0],mx[1]-mn[1],mx[2]-mn[2])/2):1; dist=radius*2.6; pan=[0,0];
  document.getElementById('info').textContent=m.name+'  ('+tris+' triangles)'+(tris?'':' - no geometry');
  draw(); }
function mul(a,b){var o=new Array(16);for(var i=0;i<4;i++)for(var j=0;j<4;j++){var s=0;for(var k=0;k<4;k++)s+=a[k*4+j]*b[i*4+k];o[i*4+j]=s;}return o;}
function draw(){ var w=cv.clientWidth,h=cv.clientHeight; if(cv.width!=w||cv.height!=h){cv.width=w;cv.height=h;}
  gl.viewport(0,0,w,h); gl.clearColor(0.09,0.09,0.12,1); gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
  gl.enable(gl.DEPTH_TEST); gl.useProgram(P);
  var f=1/Math.tan(0.4), n=dist/100, fa=dist*10, asp=w/h;
  var proj=[f/asp,0,0,0, 0,f,0,0, 0,0,(fa+n)/(n-fa),-1, 0,0,2*fa*n/(n-fa),0];
  var cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch);
  var ry=[cy,0,-sy,0, 0,1,0,0, sy,0,cy,0, 0,0,0,1], rx=[1,0,0,0, 0,cp,sp,0, 0,-sp,cp,0, 0,0,0,1];
  var tr=[1,0,0,0, 0,1,0,0, 0,0,1,0, -center[0],-center[1],-center[2],1];
  var view=mul([1,0,0,0, 0,1,0,0, 0,0,1,0, pan[0],pan[1],-dist,1], mul(rx, mul(ry, tr)));
  gl.uniformMatrix4fv(U.M,false,new Float32Array(mul(proj,view)));
  draws.forEach(function(d){
    [['p',d.p,3,gl.FLOAT,false],['t',d.t,2,gl.FLOAT,false],['c',d.c,4,gl.UNSIGNED_BYTE,true],['n',d.n,3,gl.FLOAT,false]].forEach(function(a){
      gl.bindBuffer(gl.ARRAY_BUFFER,a[1]);gl.enableVertexAttribArray(A[a[0]]);gl.vertexAttribPointer(A[a[0]],a[2],a[3],a[4],0,0);});
    gl.uniform1i(U.H,d.tex?1:0); if(d.tex){gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,d.tex);gl.uniform1i(U.T,0);}
    gl.drawArrays(gl.TRIANGLES,0,d.count); }); }
var drag=null;
cv.onmousedown=function(e){drag={x:e.clientX,y:e.clientY,b:e.button};e.preventDefault();};
cv.oncontextmenu=function(e){e.preventDefault();};
window.onmouseup=function(){drag=null;};
window.onmousemove=function(e){ if(!drag)return; var dx=e.clientX-drag.x,dy=e.clientY-drag.y; drag.x=e.clientX;drag.y=e.clientY;
  if(drag.b==2){pan[0]+=dx*dist/cv.clientHeight;pan[1]-=dy*dist/cv.clientHeight;}
  else{yaw+=dx*0.01;pitch=Math.max(-1.55,Math.min(1.55,pitch+dy*0.01));} draw(); };
cv.onwheel=function(e){dist*=Math.exp(e.deltaY*0.001);e.preventDefault();draw();};
window.onresize=draw;
var bankSel=document.getElementById('bank'), list=document.getElementById('list'), filt=document.getElementById('filter');
Object.keys(INDEX).forEach(function(b){var o=document.createElement('option');o.textContent=b;bankSel.appendChild(o);});
function fill(){ list.innerHTML=''; var q=filt.value.toLowerCase();
  INDEX[bankSel.value].forEach(function(s){ if(q&&s.toLowerCase().indexOf(q)<0)return;
    var li=document.createElement('li');li.textContent=s;li.onclick=function(){location.hash=bankSel.value+'/'+s;};
    if(location.hash.slice(1)==bankSel.value+'/'+s)li.className='on'; list.appendChild(li);}); }
bankSel.onchange=fill; filt.oninput=fill;
function route(){ var h=decodeURIComponent(location.hash.slice(1)); var b=h.split('/')[0];
  if(INDEX[b]) bankSel.value=b; fill(); if(h.indexOf('/')>0){ GLOVER.cur=null; load('viewer/models/'+h+'.js'); } }
window.onhashchange=route;
if(!location.hash) location.hash=Object.keys(INDEX)[0]+'/'+INDEX[Object.keys(INDEX)[0]][0]; else route();
</script>
"""


def write(tree, summary):
    with open(os.path.join(tree, "index.html"), "w") as f:
        f.write(_index(summary))
    index = {b["bank"]: [o["file"] for o in b["items"]] for b in summary["models"]}
    with open(os.path.join(tree, "viewer.html"), "w") as f:
        f.write(VIEWER.replace("__INDEX__", json.dumps(index)))
