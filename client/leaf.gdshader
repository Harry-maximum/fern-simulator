shader_type spatial;
render_mode cull_disabled, diffuse_burley, specular_schlick_ggx;
uniform bool botanical;
uniform bool grayscale;
varying vec3 local_p;

void vertex(){
    local_p = VERTEX;
}
float noise3(vec3 p){
    vec3 a = fract(p*.1031);
    a += dot(a,a.yzx+33.33);
    return fract((a.x+a.y)*a.z);
}
void fragment(){
    vec3 col=mix(COLOR.rgb,vec3(dot(COLOR.rgb,vec3(.28,.53,.19))),.28);
    if (!FRONT_FACING){
        NORMAL=-NORMAL;
        col=mix(col*.84,vec3(.29,.086,.016),COLOR.a);
    }
    if(botanical){
        float grit=noise3(floor(local_p*2300.));
        float vein=pow(.5+.5*cos(UV.x*71.+sin(UV.y*77.)),14.);
        col*=.965+.058*grit+.033*vein;
        BACKLIGHT=col*.27;
        RIM=.24;
        RIM_TINT=.47;
    }
    if(grayscale) col=vec3(.45);
    ALBEDO=col;
    ROUGHNESS=.81;
    SPECULAR=.26;
}
