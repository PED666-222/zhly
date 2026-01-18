### description
以传感器为单位采集与发送数据，每个传感器可以单独配置一个定时器用于控制该传感器数据的采集与发送频率。具有相同定时器的传感器被归为一组，并在定时器触发时一并采集与发送数据。

```json
{
    "telemetries": [
        {
            "name": "AD130",
            "desc": "sensor of tempture and humidity",
            "group": 0,
            "addr": 1,
            "fields": [
                {
                    "name": "temp",
                    "func": 4,
                    "addr": "0xabcd",
                    "type": "UInt16",
                    "format": null,
                    "expr": "x / 100" //option
                },
                {
                    "name": "hum",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float32",
                    "format": "ABCD",
                    "expr": "(x + 1) * 10"
                },
                {
                    "name": "hum1j",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float16",
                    "format": null,
                    "expr": null
                },
                {
                    "name": "hum2j",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float32",
                    "format": "CDAB",
                    "expr": null
                }
            ]
        },
        {
            "name": "AD140",
            "desc": "sensor of tempture and humidity",
            "group": 0,
            "addr": 2,
            "fields": [
                {
                    "name": "temp",
                    "func": 4,
                    "addr": "0xabcd",
                    "type": "UInt16",
                    "format": null,
                    "expr": "x / 100" //option
                },
                {
                    "name": "hum",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float32",
                    "format": "ABCD",
                    "expr": "(x + 1) * 10"
                },
                {
                    "name": "hum1j",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float16",
                    "format": null,
                    "expr": null
                },
                {
                    "name": "hum2j",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float32",
                    "format": "CDAB",
                    "expr": null
                }
            ]
        }
    ],
    "sendGroups": [
        {
            "name": "group1",
            "interval": 1000,
            "topics": ["/test/1", "/test/2"],
            "remote": 0,
        },
        {
            "name": "group2",
            "interval": 30000,
            "topic": ["/test/2", "/test/2"],
            "remote": 1,
        }
    ],
    "remotes": [
        {
            "name": "remote1",
            "broker": "mqtt.example.com",
            "port": 1883,
            "username": "user",
            "password": "pass",
            "keepalive": 60,
            "ctrlTopic": "/ctrl/1",
        },
        {
            "name": "remote2",
            "broker": "mqtt.example.com",
            "port": 1883,
            "username": "user",
            "password": "pass",
            "keepalive": 60,
            "ctrlTopic": "/ctrl/1",
        }
    ],
    "localPort": {
        "baudrate": 9600,
        "databits": 8,
        "stopbits": 1,
        "parity": "none"
    }
}
```
```json
{
    "GateId": "gate0001",
    "ClientId": "client0001",
    "date": "%Y-%m-%D %H:%M:S",
    "meters": [
        {
            "id": ${telemetry.x.name},
            "datas": {
                ${telemetry.x.fields.0.name}: 34,
                ${telemetry.x.fields.1.name}: 27.8,
                ...
            }
        },
        ...
    ]
}

{
    "GateId": "gate0001",
    ""
}
```
telemetry.x.fields.x.type: <"bits", "float", "int", "uint">
telemetry.x.fields.x.format: <"little", "big", "abcd", "badc", "dcba", "cdab">

### built-in commands
- 主动触发某个group

### option function to do
- 多mqtt服务器
- 为每个传感器添加一个filter,根据传感器数据来判断是否进行发送
- 针对线圈、寄存器等细化参数配置
- 透传模式
- modbus tcp
- 更好的日志处理
- 输出JSON模板
- 错误处理

## 功能
1. 提供基于配置的自动数据采集与转发功能
    - 支持多个接入设备的多个数据点位采集
    - Modbus RTU
    - Modbus TCP（todo）
    - 以传感器设备为单位的灵活配置，为每一个传感器提供
        - 可编程的触发模式，可基于配置在指定时间点进行采集与转发（todo）
        - 周期性的触发模式，可配置特定的触发周期
        - 配置多个转发目标，可以转发到不同的mqtt服务器与主题
        - 可编程的条件配置，可以根据采集的数据判断是否进行转发（todo）
    - 对数据点位的灵活处理，为每一个采集的点位数据提供
        - 格式转换，通过正确配置可对主动修正采集的数据格式
        - 简单数据计算，可对采集出的数据进行进行一定的数学计算
2. 提供mqtt透传模式。
    - 可以将接受到的mqtt消息直接透传到Modbus总线
    - 可以远程控制其在采集转发与透传模式之间的切换  （todo）
3. 提供基于配置的远程控制功能。
    - 提供自定义命令功能，可自定义配置读、写两种命令，以用于主动远程写入或读取点位数据
    - 提供一系列的内置命令，可通过内置命令获取系统运行信息与控制系统（todo）
4. 提供良好的配置接口。
    - 提供mqtt远程配置接口，可通过mqtt消息远程配置设备
    - 提供http本地配置接口，可通过以太网连接到设备进行本地配置（todo）
    - 提供多平台的GUI配置界面（网页，客户端应用，微信小程序等）（todo）

```json
message:
{
    "id": 1277,
    // "cmd": "01 03 00 01 00 01 a7 26"
    "cmd": [1, 3, 0, 1, 0, 1, 113, 42]
}

response:
{
    "id": 1277,
    "resp": "01 03 02 00 27 41 c8"
}
```

```
{
    "telemetries": [
        {
            "name": "AD130",
            "desc": "sensor of tempture and humidity",
            "group": 0,
            "addr": 1,
            "fields": [
                {
                    "name": "temp",
                    "func": 4,
                    "addr": "0xabcd",
                    "type": "UInt16",
                    "format": null,
                    "expr": "x / 100"
                },
                {
                    "name": "hum",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float32",
                    "format": "ABCD",
                    "expr": "(x + 1) * 10"
                },
                {
                    "name": "hum1j",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float16",
                    "format": null,
                    "expr": null
                },
                {
                    "name": "hum2j",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float32",
                    "format": "CDAB",
                    "expr": null
                }
            ]
        },
        {
            "name": "AD140",
            "desc": "sensor of tempture and humidity",
            "group": 0,
            "addr": 2,
            "fields": [
                {
                    "name": "temp",
                    "func": 4,
                    "addr": "0xabcd",
                    "type": "UInt16",
                    "format": null,
                    "expr": "x / 100"
                },
                {
                    "name": "hum",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float32",
                    "format": "ABCD",
                    "expr": "(x + 1) * 10"
                },
                {
                    "name": "hum1j",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float16",
                    "format": null,
                    "expr": null
                },
                {
                    "name": "hum2j",
                    "func": 4,
                    "addr": "0x0a00",
                    "type": "Float32",
                    "format": "CDAB",
                    "expr": null
                }
            ]
        }
    ],
    "sendGroups": [
        {
            "name": "group1",
            "interval": 15,
            "topics": ["test/1", "test/2"],
            "remote": 0
        },
        {
            "name": "group2",
            "interval": 10,
            "topics": ["test/3", "test/4"],
            "remote": 1
        }
    ],
    "remotes": [
        {
            "name": "remote1",
            "broker": "121.43.119.116",
            "port": 1883,
            "username": "AIIT",
            "password": "Dj3q7XvXRb1WFhjrMhbfrEFBNRSXq0cI",
            "keepalive": 60,
            "ctrlTopic": "/ctrl/1",
            "clientId": "client_0"
        },
        {
            "name": "remote2",
            "broker": "121.43.119.116",
            "port": 1883,
            "username": "AIIT",
            "password": "Dj3q7XvXRb1WFhjrMhbfrEFBNRSXq0cI",
            "keepalive": 60,
            "ctrlTopic": "/ctrl/1",
            "clientId": "client_1"
        }
    ],
    "rs485Config": {
        "baudrate": 38400,
        "databits": 8,
        "stopbits": 1,
        "parity": 0
    }
}

{
    "telemetries": [
        {
            "name": "AD130",
            "desc": "test sensor",
            "group": 0,
            "addr": 1,
            "fields": [
                {
                    "name": "channel0",
                    "func": 3,
                    "addr": "0x0",
                    "type": "UInt16",
                    "format": null,
                    "expr": null,
                },
                {
                    "name": "channel1",
                    "func": 3,
                    "addr": "0x1",
                    "type": "UInt16",
                    "format": null,
                    "expr": "x + 1",
                },
                {
                    "name": "channel2",
                    "func": 3,
                    "addr": "0x2",
                    "type": "UInt16",
                    "format": null,
                    "expr": null,
                },
                {
                    "name": "channel3",
                    "func": 3,
                    "addr": "0x3",
                    "type": "UInt16",
                    "format": null,
                    "expr": "x + 3",
                },
            ]
        }
    ],
    "sendGroups": [
        {
            "name": "group1",
            "interval": 8,
            "topics": ["/test/1", "/test/2"],
            "remote": 0
        },
        {
            "name": "group2",
            "interval": 5,
            "topics": ["/test/2", "/test/2"],
            "remote": 1
        }
    ],
    "remotes": [
        {
            "name": "remote1",
            "broker": "121.43.119.116",
            "port": 1883,
            "username": "AIIT",
            "password": "Dj3q7XvXRb1WFhjrMhbfrEFBNRSXq0cI",
            "keepalive": 60,
            "ctrlTopic": "/ctrl/1",
            "clientId": "client_0"
        },
        {
            "name": "remote2",
            "broker": "121.43.119.116",
            "port": 1883,
            "username": "AIIT",
            "password": "Dj3q7XvXRb1WFhjrMhbfrEFBNRSXq0cI",
            "keepalive": 60,
            "ctrlTopic": "/ctrl/1",
            "clientId": "client_1"
        }
    ],
    "rs485Config": {
        "baudrate": 9600,
        "databits": 8,
        "stopbits": 1,
        "parity": 0
    }
}

```