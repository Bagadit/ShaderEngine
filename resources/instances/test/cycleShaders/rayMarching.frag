#version 400 core

uniform sampler2D tex;

uniform float cameraFov;

uniform vec3 cameraPosition;

uniform vec3 cameraRight;
uniform vec3 cameraUp;
uniform vec3 cameraForward;

uniform vec2 cursorPosition;

uniform vec2 planeOffset;

in vec2 position;

out vec4 fragColor;

vec3 objectPos = vec3(0.5, 0.5, 0.5);
vec3 objectColor = vec3(0.25, 0.5, 0.25);
float objectRadius = 0.5;

vec3 lightDir = normalize(vec3(1.0, 0.0, 0.0));
vec3 lightColor = vec3(1.0, 0.98, 0.9);

/*float setSurface(vec3 coord, vec3 surf)
{
	return coord.x * surf.x + 
}*/

vec3 surf1 = normalize(vec3(0.0, -1.0, 0.0));
vec3 surf2 = normalize(vec3(1.0, 0.577, 0.0));
vec3 surf3 = normalize(vec3(-0.577, 0.577, 1.0));
vec3 surf4 = normalize(vec3(-0.577, 0.577, -1.0));

vec3 rayMarch()
{
	vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * position.x + cameraUp * position.y);

	vec3 rayPos = cameraPosition;

	float state = -1.0;
	for (float i = 0.0; i < 1.0; i += 0.0001)
	{
		//float surfDist = length(rayPos - objectPos) - objectRadius; //ball
		//float surfDist = max(max(abs(rayPos.x - objectPos.x), abs(rayPos.y - objectPos.y)), abs(rayPos.z - objectPos.z)) - objectRadius; //cube

		float surfDist = max(max(dot(rayPos, surf1) - dot(objectPos, surf1), dot(rayPos, surf2) - dot(objectPos, surf2)),
			max(dot(rayPos, surf3) - dot(objectPos, surf3), dot(rayPos, surf4) - dot(objectPos, surf4))) - objectRadius; //tetrahedron

		//float surfDist = (length(fract(rayPos) - objectPos) - objectRadius + pow(abs(floor(rayPos.x)), 2) * 0.01 + pow(abs(floor(rayPos.y)), 2) * 0.01 + pow(abs(floor(rayPos.z)), 2) * 0.01); //ball of balls
		//float surfDist = -(length(fract(rayPos) - objectPos) - objectRadius - pow(abs(floor(rayPos.x)), 2) * 0.001 - pow(abs(floor(rayPos.y)), 2) * 0.001 - pow(abs(floor(rayPos.z)), 2) * 0.001); //spunch

		if (surfDist < 0.0001)
		{
			state = pow(i * 100.0, 0.75);
			break;
		}

		state = -1.0;
		if (surfDist > 10000.0)
			break;

		rayPos += surfDist * rayDiraction;
	}

	if (state < 0.0)
		return lightColor * pow(dot(rayDiraction, lightDir), 1000.0) + vec3(0.2f);
	else
	{
		return mix(texture(tex, rayPos.xz + planeOffset).rgb, lightColor, state); //self shading

		/*vec3 N;
		if (abs(rayPos.x - objectPos.x) > abs(rayPos.y - objectPos.y) && abs(rayPos.x - objectPos.x) > abs(rayPos.z - objectPos.z))
			N = normalize(vec3(rayPos.x - objectPos.x, 0.0, 0.0));
		else if (abs(rayPos.y - objectPos.y) > abs(rayPos.x - objectPos.x) && abs(rayPos.y - objectPos.y) > abs(rayPos.z - objectPos.z))
			N = normalize(vec3(0.0, rayPos.y - objectPos.y, 0.0));
		else
			N = normalize(vec3(0.0, 0.0, rayPos.z - objectPos.z));
		return objectColor * (max(dot(N, lightDir), 0.0) + max(mix(objectColor, lightColor, state), 0.0));*/ //cube

		//return objectColor * (max(dot(rayPos - objectPos, lightDir), 0.0) + max(mix(objectColor, lightColor, state), 0.0)); //ball

		//return objectColor * (max(dot(normalize(fract(rayPos) - objectPos), lightDir), 0.0) + max(mix(objectColor, lightColor, state), 0.0)); //ball of balls

		//return objectColor * (max(dot(normalize(fract(rayPos) - objectPos), -lightDir), 0.0) + max(mix(objectColor, lightColor, state), 0.0)); //spunch
	}
}

void main()
{
	vec3 color = rayMarch();
	
	fragColor = vec4(color, 1.0f);
}