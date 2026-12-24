App:
  name: 'fun_game'

  main_scene_path: 'scenes/game.scn'
  #main_scene_path: 'scenes/test.scn'
  global_path: 'system/global.glb'

  memory_size_mb: 450
  frame_stack_alloc_size_mb: 32
  extra_engine_stack_alloc_size_mb: 64

  key_input_queue_size: 128
  pointer_input_queue_size: 128
  after_frame_job_queue_size: 64

  max_resources: 32768

  use_audio: true
  use_device_camera: true

  job_worker_count: -1
  job_worker_queue_size: 4096
  job_worker_frame_stack_alloc_size_mb_list: [16, 2]

  physics_setting:
    PhysicsSetting:
      layers:
        - PhysicsLayer:
          name: 'GROUND'
          broadphase: 'STATIC'
        - PhysicsLayer:
          name: 'PLATFORM'
          broadphase: 'DYNAMIC'
        - PhysicsLayer:
          name: 'DROP'
          broadphase: 'DYNAMIC'
        - PhysicsLayer:
          name: 'COIN'
          broadphase: 'DYNAMIC'
        - PhysicsLayer:
          name: 'CHARACTER'
          broadphase: 'DYNAMIC'
          collides_with: ['GROUND', 'PLATFORM', 'DROP', 'COIN']
        - PhysicsLayer:
          name: 'UI'
          broadphase: 'SENSOR'

  web:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 500
      wid: 720
      hei: 1280
      ful: false
      rsl:
        # 9 : 16
        - [720, 1280]

      job_worker_count: 2

  editor:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 500
      wid:
        '$window_width': 540
      hei:
        '$window_height': 960
      ful: false
      rsl:
        ## vertical
        # 9 : 19
        - [ 360,  760]
        - [ 540, 1140]
        - [ 720, 1520]

        # 9 : 19.5
        - [ 360,  780]
        - [ 540, 1170]
        - [ 720, 1560]
        #- [1080, 2340]
        #- [1179, 2556]
        #- [1320, 2868]
        #- [1440, 3120]

        # 9 : 20
        - [ 360,  800]
        - [ 540, 1200]
        - [ 720, 1600]
        #- [1080, 2400]
        #- [1440, 3200]

        # 3 : 4
        - [ 744, 1133]
        - [ 900, 1200]
        - [1200, 1600]

        # 3 : 5
        - [ 600, 1000]
        - [ 900, 1500]
        - [1200, 2000]

        # 10 : 16
        - [ 525,  840]
        - [ 600,  960]
        - [ 800, 1280]
        - [ 900, 1440]
        - [1050, 1680]
        - [1200, 1920]

        # 9 : 16
        - [ 540,  960]
        - [ 720, 1280]
        - [ 768, 1366]
        - [ 900, 1600]
        - [1080, 1920]


        ## 16 : 10
        #- [1280,  800, 'x', 900]
        #- [1440,  900, 'x', 900]
        #- [1680, 1050, 'x', 900]
        #- [1920, 1200, 'x', 900]

        ## 16 : 9
        #- [1280,  720, 'x', 1000]
        #- [1366,  768, 'x', 1000]
        #- [1600,  900, 'x', 1000]
        #- [1920, 1080, 'x', 1000]

  default:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 500
      ful: false
      rsl:
        ## vertical
        # 9 : 19
        - [ 360,  760]
        - [ 540, 1140]
        - [ 720, 1520]

        # 9 : 19.5
        - [ 360,  780]
        - [ 540, 1170]
        - [ 720, 1560]
        #- [1080, 2340]
        #- [1179, 2556]
        #- [1320, 2868]
        #- [1440, 3120]

        # 9 : 20
        - [ 360,  800]
        - [ 540, 1200]
        - [ 720, 1600]
        #- [1080, 2400]
        #- [1440, 3200]

        # 3 : 4
        - [ 744, 1133]
        - [ 900, 1200]
        - [1200, 1600]

        # 3 : 5
        - [ 600, 1000]
        - [ 900, 1500]
        - [1200, 2000]

        # 10 : 16
        - [ 525,  840]
        - [ 600,  960]
        - [ 800, 1280]
        - [ 900, 1440]
        - [1050, 1680]
        - [1200, 1920]

        # 9 : 16
        - [ 540,  960]
        - [ 720, 1280]
        - [ 768, 1366]
        - [ 900, 1600]
        - [1080, 1920]