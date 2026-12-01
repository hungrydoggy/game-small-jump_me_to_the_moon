App:
  name: 'fun_game'

  main_scene_path: 'scenes/game.scn'
  global_path: 'system/global.glb'

  memory_size_mb: 450
  frame_stack_alloc_size_mb: 32
  extra_engine_stack_alloc_size_mb: 64

  key_input_queue_size: 128
  pointer_input_queue_size: 128
  after_frame_job_queue_size: 64

  max_resources: 32768
  
  job_worker_count: -1
  job_worker_queue_size: 4096
  job_worker_frame_stack_alloc_size_mb_list: [16, 2]

  physics_setting:
    PhysicsSetting:
      layers:
        - PhysicsLayer:
          name: 'GROUND'
          broadphase: 'STATIC'
          collides_with: ['PADDLE_BAR', 'CHARACTER', 'BALL', 'ITEM', 'BULLET', 'DEBRIS']
        - PhysicsLayer:
          name: 'PADDLE_BAR'
          broadphase: 'DYNAMIC'
          collides_with: ['BRICK', 'BALL', 'DEBRIS', 'SENSOR', 'ITEM']
        - PhysicsLayer:
          name: 'BRICK'
          broadphase: 'DYNAMIC'
          collides_with: ['BALL', 'DEBRIS']
        - PhysicsLayer:
          name: 'CHARACTER'
          broadphase: 'DYNAMIC'
          collides_with: ['BALL', 'BULLET', 'DEBRIS', 'SENSOR']
        - PhysicsLayer:
          name: 'BALL'
          broadphase: 'DYNAMIC'
          collides_with: ['BALL', 'ITEM']
        - PhysicsLayer:
          name: 'ITEM'
          broadphase: 'DYNAMIC'
        - PhysicsLayer:
          name: 'BULLET'
          broadphase: 'DYNAMIC'
        - PhysicsLayer:
          name: 'DEBRIS'
          broadphase: 'DYNAMIC'
        - PhysicsLayer:
          name: 'SENSOR'
          broadphase: 'SENSOR'
        - PhysicsLayer:
          name: 'UI'
          broadphase: 'SENSOR'

  windows:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 1000
      wid: 1920
      hei: 1080
      ful: false
      ttl: true
      rsl:
        # 16:10
        - [1280,  800, 'x', 900]
        - [1440,  900, 'x', 900]
        - [1680, 1050, 'x', 900]

        # 16:9
        - [1280,  720]
        - [1366,  768]
        - [1600,  900]
        - [1920, 1080]


  steamdeck:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 1000
      wid: 1280
      hei: 800
      ful: true
      rsl:
        # 16:10
        - [1280,  800, 'x', 900]
        - [1440,  900, 'x', 900]
        - [1680, 1050, 'x', 900]

        # 16:9
        - [1280,  720]
        - [1366,  768]
        - [1600,  900]
        - [1920, 1080]

  android:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 1000
      wid: 1080
      hei: 1920
      ful: true
      rsl:
        - [1080, 1920]

  web:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 1000
      wid: 1280
      hei: 720
      ful: false
      rsl:
        # 16:9
        - [1280,  720]

      job_worker_count: 2

  editor:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 1000
      wid:
        '$window_width': 1600
      hei:
        '$window_height': 900
      ful: false
      rsl:
        # 16:10
        - [ 640,  400, 'x', 900]
        - [1280,  800, 'x', 900]
        - [1440,  900, 'x', 900]
        - [1680, 1050, 'x', 900]

        # 16:9
        - [ 640,  360]
        - [ 960,  540]
        - [1280,  720]
        - [1366,  768]
        - [1600,  900]
        - [1920, 1080]

  default:
    PlatformSetting:
      bax:
        GameBaseAxis:
          axs: 'x'
          siz: 1000
      ful: true
      rsl:
        # 16:10
        - [1280,  800, 'x', 900]
        - [1440,  900, 'x', 900]
        - [1680, 1050, 'x', 900]

        # 16:9
        - [1280,  720]
        - [1366,  768]
        - [1600,  900]
        - [1920, 1080]