uniform sampler2D iChannel0;
uniform sampler2D iChannel1;
uniform sampler2D iChannel2;
uniform sampler2D iChannel3;
uniform float iTime;
uniform vec4 iMouse;
uniform vec2 iResolution;
out vec4 C;
#define MAX_STEPS 100
#define MAX_DIST 100.0
#define SURF_DIST 0.001
#define EPSILON 0.01
#define PI 3.14159265359

struct object
{
    int id;
};
mat4 rotX (in float angle)
{
    float rad = radians (angle);
    float c = cos (rad);
    float s = sin (rad);

    mat4 mat = mat4 (vec4 (1.0, 0.0, 0.0, 0.0),
                     vec4 (0.0,   c,   s, 0.0),
                     vec4 (0.0,  -s,   c, 0.0),
                     vec4 (0.0, 0.0, 0.0, 1.0));

    return mat;
}

mat4 rotY (in float angle)
{
    float rad = radians (angle);
    float c = cos (rad);
    float s = sin (rad);

    mat4 mat = mat4 (vec4 (  c, 0.0,  -s, 0.0),
                     vec4 (0.0, 1.0, 0.0, 0.0),
                     vec4 (  s, 0.0,   c, 0.0),
                     vec4 (0.0, 0.0, 0.0, 1.0));

    return mat;
}

mat4 rotZ (in float angle)
{
    float rad = radians (angle);
    float c = cos (rad);
    float s = sin (rad);

    mat4 mat = mat4 (vec4 (  c,   s, 0.0, 0.0),
                     vec4 ( -s,   c, 0.0, 0.0),
                     vec4 (0.0, 0.0, 1.0, 0.0),
                     vec4 (0.0, 0.0, 0.0, 1.0));

    return mat;
}

// Tarefa

//Operaçoes  de translação

// Operações de escala

vec3 opTransf (vec3 p, mat4 m)
{
    return vec4 (m * vec4 (p, 1.)).xyz;
}


struct  surface
{
    float d;
    vec3 color;
    float ka;
    float kd;
    float ks;
};




float sphere(vec3 p, vec4 center)
{
    return length(p-center.xyz) - center.w;
}

float plane (vec3 p,vec4 N)
{
    return  dot(p,N.xyz)-N.w;
}

surface minS(surface s1,surface s2)
{
    return (s1.d<s2.d)?s1:s2;
}

surface getDist(vec3 p)
{
    surface ds;
    ds.d= sphere(p,vec4(0.0,1.0,5.0,1.0));
    surface dp;
    dp.d= plane(p ,vec4(0.0,1.0,0.0,0.0));
    ds.color = vec3(1.0,0.0,0.0);
    dp.color = vec3 (0.0,0.7,0.0);
    ds.ka=0.2;ds.kd=0.5;ds.ks=0.3;
    dp.ka=0.2;dp.kd=0.5;dp.ks=0.3;
    return minS(ds,dp);
}


const vec3 COLOR_BACKGROUND = vec3(0.35, 0.2, 0.25);

surface  rayMarching( vec3 camPos,vec3 dir)
{
    int i=0;
    float d_ac=0.0;
    vec3 p = camPos+d_ac*dir;
    surface ds = getDist(p);
    d_ac=ds.d;

    while ((i< MAX_STEPS)&&(ds.d>SURF_DIST)&&(d_ac<MAX_DIST))
    {
        p = camPos+d_ac*dir;
        ds= getDist(p);
        d_ac+=ds.d;
        i++;
    }
    ds.d=d_ac;
    if((i>=MAX_STEPS)||(d_ac>=MAX_DIST))
        ds.d = MAX_DIST;
    return ds;
}

vec3  estimateNormal(vec3 p)
{
    float d = getDist(p).d;
    float dx = d-getDist(vec3(p.x-EPSILON,p.y,p.z)).d;
    float dy = d-getDist(vec3(p.x,p.y-EPSILON,p.z)).d;
    float dz = d-getDist(vec3(p.x,p.y,p.z-EPSILON)).d;
    return normalize(vec3(dx,dy,dz));
}
vec3 Reflect (vec3 I,vec3 N)
{
    return I-2.0*dot(I,N)*N;
}

vec3  getLight(vec3 p,surface s,vec3 camPos)
{
    vec3 lightPos =vec3 (3.0,5.0, 1.0);
    vec3 lightColor = vec3(1.0);
    lightPos.xz+= vec2(cos(iTime*2.0*PI*0.25),sin(iTime*2.0*PI*0.25));
    vec3 lightDir = normalize(lightPos-p);
    vec3 N = estimateNormal(p);
    vec3 l = dot(N,lightDir)*(s.kd)*s.color+ s.ka*s.color;
    vec3  r = reflect(lightDir,N);
    vec3 eye = normalize(p-camPos);
    float cos_beta = dot(r,eye);
    cos_beta=clamp(cos_beta,0.0,1.0);
    cos_beta=pow(cos_beta,5);
    l+=s.ks*cos_beta*lightColor;
    //l= clamp(l,0.0,1.0);
    surface sh = rayMarching (p+EPSILON*N,lightDir);
    float ref = length(p-lightPos);
    if(sh.d<ref)
            l*=0.3;
    return l;
}

mat3 setCamera(vec3 camPos, vec3  target,vec3 vertical)
{
    vec3 cn = normalize(target-camPos);
    vec3 cv =normalize(vertical-(vertical*cn)*cn);
    vec3 cu = cross(cv,cn);
    return mat3(cu,cv,cn);
}


void main()
{
    vec2 p = (gl_FragCoord.xy -0.5*iResolution.xy)/iResolution.xy;
    vec3 col = mix(vec3 (.01,0.1,0.1),COLOR_BACKGROUND,0.5+p.y);
    vec3 camPos = vec3 (0.0,1.0,1.0);
    vec3 di =vec3(p,0.9);




    vec3 dir = normalize(di);



        vec2 mo = iMouse.xy/iResolution.xy;
    float am = mix(0.0,90.0,mo.x*iMouse.z);
    float bm = mix(0.0,90.0,mo.y*iMouse.z);
    mat4 Mry = rotY(am);
    mat4 Mrx = rotX(bm);
    mat4 M = Mrx*Mry;
    camPos=opTransf(camPos,M);
    vec3 target =vec3(0.0,1.0,5.0);
    vec3 vertical = vec3 (0.0,1.0,0.0);
    mat3 Mc = setCamera(camPos,target,vertical);
    dir=Mc*dir;
     surface s = rayMarching(camPos,dir);
    if(s.d<MAX_DIST)
    {
    vec3 ps = camPos+s.d*dir;
    vec3 l =getLight(ps,s,camPos);
    col=vec3(l);
    }
    C = vec4( col, 1.0 );
}

