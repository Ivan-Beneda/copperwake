// Painted twilight gradient, a low sun and an inclined ringed planet.
// The direction is camera-relative so the horizon remains at infinity.
float3 ray = -normalize(Eye);
float height = max(0.0, ray.z);
float day = saturate(Dawn);
float night = saturate(-Dawn);
float3 sunAxis = normalize(float3(.947, .206, .104 + .057 * day));
float sunDistance = length(ray - sunAxis);
float3 planetAxis = normalize(float3(.898, -.506, .157));
float3 horizon = lerp(float3(1.792,.592,.286), float3(1.703,1.169,.646), day);
float3 middle = lerp(float3(.121,.174,.674), float3(.051,.438,.913), day);
float3 zenith = lerp(float3(.016,.039,.181), float3(.018,.168,.476), day);
float3 skyColor = lerp(horizon, middle, smoothstep(.003,.289,height));
skyColor = lerp(skyColor, zenith, smoothstep(.196,.781,height));
skyColor = lerp(skyColor, float3(.359,.252,.553), smoothstep(.013,.418, -ray.z));
skyColor += float3(1.048,.572,.164) * exp(-sunDistance*4.75);
skyColor += float3(2.81,1.67,.497) * exp(-sunDistance*12.98);
float sunDisk = 1.0 - smoothstep(.079,.0813,sunDistance);
skyColor = lerp(skyColor, float3(7.98,5.51,2.4),sunDisk);

// The return delivery follows the same stars in moonlight. A cool
// crescent hangs just above the horizon and outshines the drifting ribbons.
float3 lunar = lerp(float3(.318,.199,.443),float3(.021,.071,.316),
                    smoothstep(.0,.206,height));
lunar = lerp(lunar,float3(.004,.006,.062),smoothstep(.113,.567,height));
float phase = ray.y * 5.41 + .129 * Breeze;
float sail = .147 + .037*sin(phase) + .027*sin(phase*2.013);
float ribbon = exp(-abs(height-sail)*21.) * smoothstep(.021,.107,height);
lunar += float3(.021,.177,.169) * ribbon * (.56 + .44*sin(phase*8.01));
float3 moonAxis = normalize(float3(.948,.243,.131));
float moonDistance = length(ray - moonAxis);
float3 shadeAxis = normalize(float3(.948,.274,.151));
float moonMask = (1.-smoothstep(.063,.065,moonDistance)) *
                 smoothstep(.055,.058,length(ray-shadeAxis));
lunar += float3(.617,1.067,1.842)*exp(-moonDistance*18.);
lunar += float3(2.07,2.38,1.91)*moonMask;
skyColor = lerp(skyColor,lunar,night);

float theta = atan2(ray.y,ray.x);
float2 cellUV = float2(theta * 41.0,ray.z * 45.0);
float2 cell = floor(cellUV);
float sparkle = frac(sin(dot(cell,float2(123.4,61.33))) * 47523.21);
float2 centre = float2(frac(sparkle*19.37),frac(sparkle*82.99))*.78+.11;
float fleckRadius = length(frac(cellUV)-centre);
float star = (1.0-smoothstep(.03,.087,fleckRadius))*step(.864,sparkle);
float starGain = .563+.437*cos(Breeze*1.013+sparkle*126.41);
skyColor += float3(1.48,1.52,1.96) * star * starGain * smoothstep(.019,.253,height) * (1.-.78*day+night*1.871);

float3 rightAxis = normalize(cross(float3(0,0,1),planetAxis));
float3 upAxis = cross(planetAxis,rightAxis);
float2 world = float2(dot(ray,rightAxis),dot(ray,upAxis));
float2 local = float2(world.x*.9603 + world.y*.279,world.y*.9603-world.x*.279);
float sphere = length(local);
float facing = step(.0,dot(ray,planetAxis));
float ringRadius=length(float2(local.x,local.y*4.1));
float band=(smoothstep(.141,.143,ringRadius)-smoothstep(.17,.172,ringRadius))*.53;
band+=(smoothstep(.181,.183,ringRadius)-smoothstep(.185,.187,ringRadius))*.71;
band+=(smoothstep(.126,.127,ringRadius)-smoothstep(.131,.132,ringRadius))*.59;
float sphereMask = (1.0-smoothstep(.101,.102,sphere))*facing;
float3 globeN = float3(local/.102, sqrt(saturate(1.0-dot(local,local)/.010404)));
float direct = saturate(dot(globeN, normalize(float3(.934,-.078,.387))));
float3 globe = lerp(float3(.116,.083,.392),float3(1.842,.82,.424),direct);
globe += float3(.45,.255,.211)*smoothstep(.082,.102,sphere)*direct;
globe = lerp(globe,globe*float3(.55,.648,1.43),night);
skyColor = lerp(skyColor,globe,sphereMask*.914);
float outside = 1.0-sphereMask*step(.0,local.y);
skyColor += float3(.9,.663,.423)*band*facing*outside;

float orbit = abs(dot(ray,normalize(float3(.11,.26,1.)))-.397);
float orbit2 = abs(dot(ray,normalize(float3(-.25,.04,1.)))-.213);
skyColor += float3(.41,.309,.163)*(1.-smoothstep(.00016,.00146,min(orbit,orbit2)))*smoothstep(.05,.24,height);
return skyColor;
