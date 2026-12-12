# === [덩어리 1] frame_core 부품 조립 ===
add_library(frame_core STATIC src/frame_buffer.cpp)                       # 1) 정적 라이브러리 생성
target_include_directories(frame_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include) # 2) 헤더 경로 (공유)
target_compile_features(frame_core PUBLIC cxx_std_17)                     # 3) C++17 표준 (공유)
target_compile_options(frame_core PRIVATE -Wall -Wextra -Wpedantic)       # 4) 경고 옵션 (내부용)

# === [덩어리 2] frame_cli 실행 파일 조립 ===
add_executable(frame_cli src/main.cpp)                                    # 5) 실행 파일 생성
target_link_libraries(frame_cli PRIVATE frame_core)                       # 6) 부품 연결 (2, 3번 자동 상속)
target_compile_options(frame_cli PRIVATE -Wall -Wextra -Wpedantic)        # 7) 실행 파일용 경고 옵션

타겟중심, add단위로 보기 add+options 

public 나랑 나를 링크하는애들에게 적용
private 나만 적용 
interface cpp파일없이 전파할때 

헤더경로등록 (추후 링크시 경로전달) , C++버전선택 경고옵션 
실행파일에 링크해서 실행파일용 경고옵션추가 흐름
