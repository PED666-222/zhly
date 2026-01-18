[1, 6, 0, 52, 0, 1, 9, 196]     # enable all
[1, 6, 0, 52, 0, 0, 200, 4]     # disable all
[1, 3, 0, 0, 0, 16, 68, 6]      # read status 0 ~ 16
[1, 6, 0, 4, 0, 0, 200, 11]     # disable 4

```json
// VFD004M21A

/{clientId}/config
{
    "mqtt" : {
        "addr" : "121.43.228.68",
        "port" : 1883,
        "client_id" : "saodmsafasd",
        "username" : "AIIT",
        "password" : "AIIT2025",
        "topic" : "/device/data",
        "period" : 10,
    },
    "rs485" : {
        "baudrate": 38400,
        "databits": 8,
        "stopbits": 2,
        "parity": 0
    },
    "map_data" : {
        "V" : {
            
        }
    },
    "devices" : [
        {
            "name": "device1",
            "addr": 1,
            "datas" : [
                {
                    "name" : "F",
                    "ops" : "P(3)",
                    "precision": 2,
                    "threshold" : null,
                },
                {
                    "name" : "F_out",
                    "ops" : "S(3)",
                    "precision": 2,
                    "threshold" : null,
                },
                {
                    "name" : "I_out",
                    "ops" : "S(4)",
                    "precision": 1,
                    "threshold_l" : null,
                    "threshold_r" : null,
                },
                {
                    "name" : "H",
                    "ops" : "combine(S(11), S(12))",
                    "precision": 2,
                    "threshold" : null,
                }
            ]
        }
    ]
}

/{clientId}/ctrl
{
    "addr": 2,
    "code": 0,
    "value" : 1,
}
```

#### S
id: 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7
- 0: 错误码
    > value: 如表所示
    > info: 不等于0默认上报
- 1: LED状态
    > value: 如表所示
- 2: 
    > value:
    - 1: 主頻率來源由通信界面
- 3: 
    >value:
    - 1: 主頻率來源由模擬信號輸入
- 4: 
    >value: 
    - 1: 運轉指令由通信界面
- 5: 
    >value:
    - 1: 參數鎖定
- 6: 状态
    >value:
    - 0: 停机
    - 1: 运转
- 7: 
    >value:
    - 1: 有 JOG 指令
report_state: 0 | 1 | null
> 该状态值为0或1时立刻上报

#### ctrl code
code : 0 | 1 | 2 | 3 | 4
- 0: 重置设备
    > value: ignore
- 1: 设置频率
    > value: 要设置的频率（保留两位小数）
- 2: 启停
    > value:
    - 0: 无功能
    - 1: 停止 
    - 2: 启动
    - 3: JOG启动
- 3: 方向控制
    > value:
    - 0: 无功能
    - 1: 正方向
    - 2: 反方向
    - 3: 反转
- 4: E.F.
    > value:
    - 0: OFF
    - 1: ON
