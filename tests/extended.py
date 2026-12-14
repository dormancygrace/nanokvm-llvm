"""Generate independent C loops and a scalar GCC oracle, including tail guards."""
from pathlib import Path
import json
cases={}
code=['typedef unsigned u;']
oracle=['typedef unsigned u; typedef unsigned long ul;']
def case(name,T,expr,op,A=None,ref=None,red=None):
 A=A or T
 params=f'{T}*restrict d,const {A}*restrict a,const {A}*restrict b,u n'
 ret=T if red else 'void'
 sig=f'{ret} {name}({params})'
 body=(f'{T} r={red};' if red else '')+'for(u i=0;i<n;i++)'+('r=' if red else 'd[i]=')+expr+';'+('return r;' if red else '')
 hint=''
 if name in ['xdivu64','xdiv64','xremu64','xrem64','xsqrt64']:
  body=body.replace('for(u','\n#ifdef FORCE\n#pragma clang loop vectorize_width(2)\n#endif\nfor(u')
 code.append(sig+'{'+body+'}')
 cases[name]=op.split()
 oracle.append(sig+';')
 # Avoid signed overflow in every oracle. Keep float operations finite.
 fp=A in ['float','double']
 val=('((int)(i*37%139)-65)*0.125' if fp else '(i*2654435769u)^((ul)i<<39)^0xc300d77a')
 val2=('(i*13%97+1)*0.0625' if fp else '((i*16381u+17)%761)|1')
 if 'sqrt' in name or name.startswith('xintunsigned'):val='(i*351%397)*0.03125'
 if 'div' in name or 'rem' in name:val2='(i%29)+1'
 if 'sign' in name and fp:val2='((int)(i%31)-14)*0.25'
 if 'mask' in name and fp:val='(i%9?((int)i-35)*0.25:__builtin_nan(""))'
 oracle.append(f'''static int test_{name}(void){{
 static {T} d[264],c[264];static {A} a[264],b[264];
 for(u i=0;i<264;i++){{a[i]={val};b[i]={val2};}}
 for(u n=0;n<=257;n++){{
 for(u i=0;i<264;i++)c[i]=d[i]=({T})(i+17);
 ''')
 calc=(ref or expr).replace('d[i]','c[i]')
 if red:
  oracle.append(f'{T} r={red};for(u i=0;i<n;i++)r={calc};if({name}(d,a,b,n)!=r)return 1;')
 else:
  oracle.append(f'{name}(d,a,b,n);for(u i=0;i<n;i++)c[i]={calc};')
 oracle.append('for(u j=0;j<sizeof(d);j++)if(((unsigned char*)c)[j]!=((unsigned char*)d)[j])return 1;}return 0;}')
for T,tag in [('unsigned long','64'),('unsigned','32')]:
 for nm,oper in [('add','+'),('mul','*'),('divu','/'),('remu','%')]:
  case('x'+nm+tag,T,'a[i]'+oper+'b[i]','v'+nm+'.vv')
 for nm,oper in [('div','/'),('rem','%')]:
  case('x'+nm+tag,T.replace('unsigned','signed'),'a[i]'+oper+'b[i]','v'+nm+'.vv')
for T,tag,s in [('float','32','f'),('double','64','')]:
 for nm,expr in [('add','a[i]+b[i]'),('sub','a[i]-b[i]'),('mul','a[i]*b[i]'),('div','a[i]/b[i]'),('macc',f'__builtin_fma{s}(a[i],b[i],d[i])')]:
  case('xvf'+nm+tag,T,expr,'vf'+nm+'.vv')
 case('xsqrt'+tag,T,'__builtin_sqrt'+s+'(a[i])','vfsqrt.v')
 case('xabs'+tag,T,'__builtin_fabs'+s+'(a[i])','vfabs.v|vfsgnjx.vv')
 case('xneg'+tag,T,'-a[i]','vfneg.v|vfsgnjn.vv')
 case('xsign'+tag,T,f'__builtin_copysign{s}(a[i],b[i])','vfsgnj.vv')
 case('xfmask'+tag,T,'a[i]<b[i]?b[i]:3','vmflt.vv|vmfle.vv vmerge.vvm')
 for sig in ['signed','unsigned']:
  case('xcvt'+sig+tag,T,'a[i]','vfcvt.f.x'+('u' if sig=='unsigned' else '')+'.v',sig+(' long' if tag=='64' else ''))
  case('xint'+sig+tag,sig+(' long' if tag=='64' else ''),'a[i]','vfcvt.x'+('u' if sig=='unsigned' else '')+'.f.v',T)
case('xmask','unsigned' ,'a[i]<b[i]?a[i]:5','vmsltu.vv|vmsleu.vv vmerge.vvm')
case('xmask2','int','a[i]==b[i]?b[i]:-1','vmseq.vv|vmsne.vv vmerge.vvm')
for t,w in [('char','b'),('short','h'),('int','w')]:
 for sig in ['signed','unsigned']:
  case('xextend'+sig+w,'long','a[i]+(long)b[i]','vl'+w+('u' if sig=='unsigned' else '')+'.v'+(('|vwadd'+('u' if sig=='unsigned' else '')+'.vv') if w=='w' else ''),sig+' '+t)
 case('xnarrow'+w,'unsigned '+t,'(a[i]+b[i])','vs'+w+'.v','unsigned long')
for kind,expr,ref in [('add','a[i],b[i]','a[i]+b[i]<a[i]?~0u:a[i]+b[i]'),('sub','a[i],b[i]','a[i]<b[i]?0:a[i]-b[i]')]:
 case('xsat'+kind,'unsigned','__builtin_elementwise_'+kind+'_sat('+expr+')','v'+('saddu' if kind=='add' else 'ssubu')+'.vv',ref=ref)
for nm,op,init in [('sum','+','0'),('and','&','~0u'),('or','|','0'),('xor','^','0')]:
 case('xred'+nm,'unsigned','r'+op+'a[i]','vred'+nm+'.vs',red=init)
case('xdot','unsigned','r+a[i]*b[i]','vmul.vv vredsum.vs',red='0')
case('xredmin','unsigned','r<a[i]?r:a[i]','vredminu.vs',red='~0u')
case('xredmax','unsigned','r>a[i]?r:a[i]','vredmaxu.vs',red='0')
oracle.append('int main(void){'+''.join(f'if(test_{k}())return {i+1};' for i,k in enumerate(cases))+'return 0;}')
Path('extended.c').write_text('\n'.join(code)+'\n')
Path('ref.c').write_text('\n'.join(oracle)+'\n')
Path('expected.json').write_text(json.dumps(cases,indent=2))
