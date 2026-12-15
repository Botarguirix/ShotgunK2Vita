/* Lua <-> C equivalence for the native fast paths added after 00.78.
 *
 * Pure helpers (split, sg_tick_counters, sg_upe_phys, sg_depth_lists) are
 * compared with verbatim copies of the original Lua on randomized inputs.
 * sg_trace_dist is compared inside a real scripted run: trace_hdist and
 * trace_piece_dist are wrapped so every call first runs the original Lua,
 * then the native BFS on the same board, and any difference is counted and
 * the Lua result restored, so the run itself follows the original path.
 * Usage: sg_fast_paths_probe <prepared game dir with the original code.lua> */
#include "runtime.h"
#include "graphics.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static const char *pure_checks =
"local function ref_split(str,sep)\n"
"	local a={}\n"
"	while #str>0 do\n"
"		for i=1,#str do\n"
"			if #sep==0 or sub(str,i,i+#sep-1)==sep then\n"
"				add(a,sub(str,1,#sep==0 and i or i-1))\n"
"				str=sub(str,i+max(#sep,1),#str)\n"
"				if #str==0 then add(a,\"\") end\n"
"				break\n"
"			elseif i==#str then\n"
"				add(a,str)\n"
"				str=\"\"\n"
"				break\n"
"			end\n"
"		end\n"
"	end\n"
"	return a\n"
"end\n"
"local function ref_counters(e)\n"
"	for v,n in pairs(e) do	if sub(v,1,2)==\"c_\" then\n"
"		n=n+(e.rev_c and 1 or -1)\n"
"		e[v]= n>0 and n or nil\n"
"	end end\n"
"end\n"
"local function ref_phys(e)\n"
"	e.t=e.t+1\n"
"	e.vx=e.vx*e.frict\n"
"	e.vy=e.vy*e.frict\n"
"	e.x=e.x+e.vx\n"
"	e.y=e.y+e.vy\n"
"	if e.vz then\n"
"		e.vz=e.vz*e.frict\n"
"		e.z=(e.z or 0 )+e.vz\n"
"		e.vz=e.vz+e.we\n"
"	else\n"
"		e.vy=e.vy+e.we\n"
"	end\n"
"	e.dcx=e.dcx*.9\n"
"	e.dcy=e.dcy*.9\n"
"	if abs(e.dcx)<1 then e.dcx=0 end\n"
"	if abs(e.dcy)<1 then e.dcy=0 end\n"
"end\n"
"local function ref_depth(ents)\n"
"	local a={}\n"
"	for i=0,15 do add(a,{}) end\n"
"	for e in all(ents) do add(a[e.dp+1],e) end\n"
"	return a\n"
"end\n"
"local function same(a,b)\n"
"	for k,v in pairs(a) do if b[k]~=v then return false,k end end\n"
"	for k,v in pairs(b) do if a[k]~=v then return false,k end end\n"
"	return true\n"
"end\n"
"local function copy(t) local c={} for k,v in pairs(t) do c[k]=v end return c end\n"
"math.randomseed(20261213)\n"
"local R=math.random\n"
"assert(type(split)=='function' and ref_split~=split, 'split not native')\n"
"local seps={'',',',';;','ab',',;,','a'}\n"
"local n=0\n"
"for i=1,4000 do\n"
"	local s='' for k=1,R(0,12) do local c=R(1,5) s=s..sub('ab,;x',c,c) end\n"
"	local sep=seps[R(1,#seps)]\n"
"	local ok,k=same(ref_split(s,sep),split(s,sep))\n"
"	assert(ok,'split mismatch for \"'..s..'\" sep \"'..sep..'\"')\n"
"	n=n+1\n"
"end\n"
"FP_SPLIT=n\n"
"n=0\n"
"for i=1,4000 do\n"
"	local e={x=R(),name='e',rev_c=R()<0.3 or nil,cx=R(1,4),[1]=R(1,4)}\n"
"	for k=1,R(0,6) do e['c_'..k]=R(-2,6) end\n"
"	if R()<0.2 then e.c_=R(1,3) end\n"
"	if R()<0.2 then e.c_s=tostring(R(1,4)) end\n"
"	local a,b=copy(e),copy(e)\n"
"	ref_counters(a) sg_tick_counters(b,b.rev_c)\n"
"	local ok,k=same(a,b) assert(ok,'tick_counters mismatch at '..tostring(k))\n"
"	n=n+1\n"
"end\n"
"FP_COUNTERS=n\n"
"n=0\n"
"for i=1,4000 do\n"
"	local e={t=R(0,99),vx=R()*8-4,vy=R()*8-4,x=R()*320,y=R()*180,frict=R(),we=R()*0.5,dcx=R()*6-3,dcy=R()*6-3}\n"
"	if R()<0.5 then e.vz=R()*4-2 if R()<0.5 then e.z=R()*10 end end\n"
"	if R()<0.1 then e.vx=0 e.vy=0 e.we=0 end\n"
"	local a,b=copy(e),copy(e)\n"
"	ref_phys(a) sg_upe_phys(b)\n"
"	local ok,k=same(a,b) assert(ok,'upe_phys mismatch at '..tostring(k))\n"
"	n=n+1\n"
"end\n"
"FP_PHYS=n\n"
"n=0\n"
"for i=1,500 do\n"
"	local ents={} for k=1,R(0,60) do ents[k]={dp=R(0,15),id=k} end\n"
"	local a,b=ref_depth(ents),sg_depth_lists(ents)\n"
"	assert(#a==16 and #b==16,'depth list count')\n"
"	for d=1,16 do assert(#a[d]==#b[d],'depth size') for j=1,#a[d] do assert(a[d][j]==b[d][j],'depth order') end end\n"
"	n=n+1\n"
"end\n"
"FP_DEPTH=n\n";

/* Wrappers installed before the scripted run. */
static const char *trace_wrappers =
"FP_H,FP_P,FP_BAD,FP_MSG=0,0,0,nil\n"
"local KNOWN={wdist=1,rdist=1,qdist=1,bdist=1,kdist=1,gdist=1,ddist=1}\n"
"local function hmode(key)\n"
"	if key=='wdist' or key=='gdist' then return {'walk'} end\n"
"	if key=='rdist' then return {'lines',0,3,stack.rook_minr or 1,12} end\n"
"	if key=='qdist' then return {'lines',0,7,stack.queen_minr or 1,12} end\n"
"	if key=='bdist' then return {'lines',4,7,stack.bishop_minr or 1,12} end\n"
"	if key=='kdist' then return {'knight'} end\n"
"	if key=='ddist' then return {'diag8'} end\n"
"	return {'free4'}\n"
"end\n"
"local function bad(msg) FP_BAD=FP_BAD+1 FP_MSG=FP_MSG or msg end\n"
"local orig_h=trace_hdist\n"
"trace_hdist=function(key,start,gnx)\n"
"	orig_h(key,start,gnx)\n"
"	if gnx and not KNOWN[key] then return end\n"
"	local n=xmax*ymax local ref,dist={},{}\n"
"	for i=1,n do local sq=squares[i] if sq then ref[i]=sq[key] dist[i]=sq.dist end end\n"
"	sg_trace_dist(key,start,hmode(key))\n"
"	for i=1,n do local sq=squares[i] if sq and (sq[key]~=ref[i] or sq.dist~=dist[i]) then\n"
"		bad(key..' at '..sq.px..','..sq.py..' lua='..tostring(ref[i])..' c='..tostring(sq[key]))\n"
"		sq[key]=ref[i] sq.dist=dist[i]\n"
"	end end\n"
"	FP_H=FP_H+1\n"
"end\n"
"local orig_p=trace_piece_dist\n"
"trace_piece_dist=function(e)\n"
"	orig_p(e)\n"
"	if not hero or not hero.sq then return end\n"
"	local mode={'free4'}\n"
"	if e.seek=='bdist' then mode={'lines',4,7,stack.bishop_minr or 1,12} end\n"
"	if e.seek=='rdist' then mode={'lines',0,3,stack.rook_minr or 1,12} end\n"
"	if e.seek=='qdist' then mode={'lines',0,7,stack.queen_minr or 1,12} end\n"
"	if e.seek=='kdist' then mode={'knight'} end\n"
"	local dgr={}\n"
"	sg_trace_dist(nil,{get_hero_sq()},mode,e,dgr)\n"
"	for sq in all(squares) do if dgr[sq]~=e.dgr[sq] then\n"
"		bad('piece '..tostring(e.seek)..' at '..sq.px..','..sq.py..' lua='..tostring(e.dgr[sq])..' c='..tostring(dgr[sq]))\n"
"	end end\n"
"	FP_P=FP_P+1\n"
"end\n";

int main(int argc,char **argv){
 if(argc<2)return 2;
 int ok=sg_boot(argv[1],stdout);
 if(ok)ok=sg_host_eval(pure_checks);
 printf("FAST_PATH_PURE=%s\n",ok?"passed":"failed");
 if(!ok){fprintf(stderr,"%s\n",sg_error());sg_close();return 1;}
 if(!sg_host_eval("print('split='..FP_SPLIT..' counters='..FP_COUNTERS..' phys='..FP_PHYS..' depth='..FP_DEPTH)"))return 1;
 ok=sg_host_eval(trace_wrappers);
 uint32_t *pixels=malloc(320*180*4);if(!pixels){sg_close();return 2;}
 /* Same scripted route as test_combat.c: menus, board, moves and shots. */
 for(int frame=0;ok&&frame<6000;frame++){
  unsigned buttons=0;
  if(frame==300||frame==400||frame==650||frame==900||frame==1200||frame==1500||frame==1800||frame==2100||frame==2400||frame==2700||frame==3000||frame==3300)buttons=SG_CROSS;
  if(frame==1600||frame==1700)buttons=SG_DOWN;
  int rx=128,ry=128;
  if(frame>=3800){double a=(frame-3800)*6.283185307179586/480;rx=128+(int)(120*cos(a));ry=128+(int)(120*sin(a));}
  if(frame>=4000&&frame%180==40)buttons|=SG_R;
  if(frame>=4100&&frame%180==100)buttons|=SG_TRIANGLE;
  ok=sg_step(buttons,128,128,rx,ry,0,160,90);sg_present(pixels,320,180);
 }
 free(pixels);
 if(!ok){fprintf(stderr,"%s\n",sg_error());sg_close();return 1;}
 sg_host_eval("print('trace_hdist_calls='..FP_H..' trace_piece_calls='..FP_P..' mismatches='..FP_BAD..(FP_MSG and (' first='..FP_MSG) or ''))");
 int calls=sg_host_eval("assert(FP_H>0 and FP_P>0)"),clean=sg_host_eval("assert(FP_BAD==0)");
 printf("FAST_PATH_TRACE=%s\n",calls&&clean?"passed":calls?"failed":"not_exercised");
 sg_close();return calls&&clean?0:1;
}
