#version 460
#extension GL_GOOGLE_include_directive : require

/// buffers
layout(set=0, binding=0)
#include "./common/global_data.glsl"



/// in
layout (location = 0) in vec2 i_position;



/// out
layout(location = 0) out vec2 o_texcoord;


mat4 _makeScaleMat (vec3 scale) {
  return mat4(
    scale.x, 0.0    , 0.0    , 0.0,
    0.0    , scale.y, 0.0    , 0.0,
    0.0    , 0.0    , scale.z, 0.0,
    0.0    , 0.0    , 0.0    , 1.0
  );
}


mat4 _makeTranslationMat (vec3 translation) {
  return mat4(
    1.0, 0.0, 0.0, 0.0,
    0.0, 1.0, 0.0, 0.0,
    0.0, 0.0, 1.0, 0.0,
    translation.x, translation.y, translation.z, 1.0
  );
}


void main () {
  gl_Position = vec4(i_position, 0.0f, 1.0f);
	//o_texcoord =
	//		(
	//			_makeScaleMat(
	//				vec3(
	//					float(global_data.screen_width ) / float(global_data.window_width ),
	//					float(global_data.screen_height) / float(global_data.window_height),
	//					1
	//				)
	//			)
	//			* _makeTranslationMat(vec3(0.5, 0.5, 0.0))
	//			* _makeScaleMat(vec3(0.5, -0.5, 1))
	//			* vec4(i_position, 0.0f, 1.0f)
	//		).xy;


  // 1. 먼저 기본 UV 좌표를 구합니다.
  vec2 base_uv = (
    _makeTranslationMat(vec3(0.5, 0.5, 0.0))
    * _makeScaleMat(vec3(0.5, -0.5, 1.0))
    * vec4(i_position, 0.0f, 1.0f)
  ).xy;

  // 2. 화면과 윈도우의 종횡비를 계산합니다.
  float window_aspect = float(global_data.window_width) / float(global_data.window_height);
  float screen_aspect = float(global_data.screen_width) / float(global_data.screen_height);

  vec2 scale = vec2(1.0);
  
  // 3. 비율을 비교하여 빈 공간(레터박스)이 생기는 방향의 스케일을 늘려줍니다.
  if (window_aspect > screen_aspect) {
      // 윈도우가 가로로 더 넓은 경우 -> X축(좌우)에 여백 생성
      scale.x = window_aspect / screen_aspect;
  } else {
      // 윈도우가 세로로 더 긴 경우 -> Y축(상하)에 여백 생성
      scale.y = screen_aspect / window_aspect;
  }

  // 4. UV의 중앙(0.5, 0.5)을 기준으로 스케일을 적용합니다.
  o_texcoord = (base_uv - vec2(0.5)) * scale + vec2(0.5);
}

