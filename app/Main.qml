import QtQuick 2.6

Rectangle {
    id: root
    color: "#eef3f6"
    property bool history: false
    property bool settings: false
    property real k: Math.min(width/380, height/650)
    property color ink: "#122c42"
    property color muted: "#526c80"
    property color accent: "#00776e"
    onSamplesChanged: if(chart) chart.requestPaint()
    property var samples: meter.rows
    property var values: samples.filter(function(r){return r.value!==""}).map(function(r){return Number(r.value)})
    property real lo: values.length ? Math.min.apply(null,values) : 0
    property real hi: values.length ? Math.max.apply(null,values) : 0
    function label(n){return values.length ? n.toFixed(2)+"°" : "—"}
    Item {
        width: Math.min(parent.width-36*k,510*k); height: parent.height-42*k; anchors.centerIn: parent
        Text {text:"Факел"; font.pixelSize:26*k; font.bold:true; color:ink}
        Rectangle {
            anchors.right:parent.right; width:124*k; height:32*k; radius:16*k
            color:meter.live?"#d1eee5":"#ffe3c2"
            Text {anchors.centerIn:parent; text:meter.state; font.pixelSize:12*k; color:meter.live?accent:"#874309"}
        }
        Rectangle {
            y:48*k; width:parent.width; height:43*k; color:"#dfe8ee"; radius:12*k
            Row {
                anchors.fill:parent
                Repeater {
                    model:["Сейчас","История","Связь"]
                    delegate: Rectangle {
                        width:parent.width/3; height:parent.height; radius:12*k
                        color:(settings?2:history?1:0)===index?ink:"transparent"
                        Text {anchors.centerIn:parent; text:modelData; color:parent.color==ink?"white":ink; font.pixelSize:14*k}
                        MouseArea {anchors.fill:parent; onClicked:{history=index===1; settings=index===2; meter.selectPage(0)}}
                    }
                }
            }
        }
        Item {
            id: body; y:109*k; width:parent.width; height:parent.height-y-40*k
            visible:!history&&!settings
            Rectangle {
                width:parent.width; height:180*k; radius:20*k; color:ink
                Text {x:20*k; y:18*k; text:"DS18B20   /   Arduino Uno"; color:"#b7d7e5"; font.pixelSize:15*k}
                Text {x:18*k; y:48*k; text:(meter.reading||"—")+" °C"; color:"white"; font.pixelSize:57*k; font.bold:true}
                Text {x:20*k; y:140*k; text:samples.length?"Последняя запись   "+samples[0].time:"Ждём первое измерение"; color:"#93e7d4"; font.pixelSize:13*k}
            }
            Rectangle {
                y:194*k; width:parent.width; height:parent.height-y; radius:20*k; color:"white"
                Text {x:18*k; y:16*k; text:"Последние замеры"; color:ink; font.bold:true; font.pixelSize:17*k}
                Text {anchors.right:parent.right; anchors.rightMargin:18*k; y:18*k; text:samples.length+" / 60"; color:muted; font.pixelSize:13*k}
                Canvas {
                    id: chart; x:18*k; y:54*k; width:parent.width-2*x; height:parent.height-y-75*k
                    onPaint:{
                        var c=getContext("2d"); c.clearRect(0,0,width,height)
                        c.strokeStyle="#dee8ed"; c.lineWidth=1
                        for(var i=1;i<5;i++){c.beginPath();c.moveTo(0,i*height/5);c.lineTo(width,i*height/5);c.stroke()}
                        var span=Math.max(1,hi-lo+0.25), last=null
                        c.strokeStyle="#008675"; c.fillStyle="#008675"; c.lineWidth=2.5*k
                        for(i=samples.length-1;i>=0;i--){
                            if(!samples[i].value){last=null;continue}
                            var px=width-5-i*(width-10)/59, py=height*(0.5-(Number(samples[i].value)-(hi+lo)/2)/span)
                            if(last){c.beginPath();c.moveTo(last[0],last[1]);c.lineTo(px,py);c.stroke()}
                            c.beginPath();c.arc(px,py,i===0?4:1.6,0,Math.PI*2);c.fill(); last=[px,py]
                        }
                    }
                    
                    onVisibleChanged:requestPaint()
                }
                Row {
                    width:parent.width; anchors.bottom:parent.bottom; anchors.bottomMargin:14*k
                    Repeater {
                        model:[label(lo),label(values.reduce(function(a,b){return a+b},0)/Math.max(1,values.length)),label(hi)]
                        delegate: Column {
                            width:parent.width/3
                            Text {anchors.horizontalCenter:parent.horizontalCenter; text:["Минимум","Среднее","Максимум"][index]; color:muted; font.pixelSize:12*k}
                            Text {anchors.horizontalCenter:parent.horizontalCenter; text:modelData; font.pixelSize:19*k; color:ink; font.bold:true}
                        }
                    }
                }
            }
        }
        Item {
            y:body.y; height:body.height; width:body.width; visible:history
            Row {
                width:parent.width; height:40*k
                Repeater {
                    model:["‹ Новее","Стр. "+(meter.page+1),"Старее ›"]
                    delegate: Rectangle {
                        width:parent.width/3; height:parent.height; color:"transparent"
                        Text {anchors.centerIn:parent; text:modelData; color:index===1?ink:accent; font.pixelSize:15*k}
                        MouseArea {anchors.fill:parent; onClicked:{meter.selectPage(meter.page+index-1); list.positionViewAtBeginning()}}
                    }
                }
            }
            ListView {
                id:list; y:48*k; width:parent.width; height:parent.height-y; clip:true; model:samples
                delegate: Rectangle {
                    width:list.width; height:44*k; color:index%2?"#f6fafc":"white"
                    Text {anchors.verticalCenter:parent.verticalCenter; x:12*k; text:modelData ? modelData.time : ""; color:muted; font.pixelSize:14*k}
                    Text {anchors.verticalCenter:parent.verticalCenter; anchors.right:parent.right; anchors.rightMargin:12*k
                        text:!modelData?"":modelData.value?modelData.value+" °C":modelData.status; color:modelData && modelData.value?accent:"#a84820"; font.bold:true; font.pixelSize:15*k}
                }
            }
        }
        Column {
            visible:settings; y:body.y; width:body.width; spacing:14*k
            Rectangle {
                visible:meter.supportsBluetooth
                width:parent.width; height:46*k; radius:10*k; color:accent
                Text {anchors.centerIn:parent; color:"white"; font.pixelSize:16*k
                    text:meter.bluetooth ? "Переподключить HC-05" : "Подключить HC-05"}
                MouseArea {anchors.fill:parent; onClicked:{ip.focus=false; meter.openBluetooth()}}
            }
            Text {visible:meter.supportsBluetooth; width:parent.width; wrapMode:Text.Wrap; color:muted; font.pixelSize:14*k
                text:(meter.bluetooth ? "Bluetooth · "+meter.state : "Активен TCP")+"\nHC-05 · 98:DA:50:03:E6:74 · SPP · 1.0.2"+(meter.bluetooth && meter.radioDetail ? "\n"+meter.radioDetail : "")}
            Text {text:"Адрес компьютера"; font.pixelSize:19*k; font.bold:true; color:ink}
            Rectangle {
                width:parent.width; height:48*k; color:"white"; radius:10*k
                TextInput {id:ip; width:parent.width-28*k; anchors.centerIn:parent; text:meter.host; color:ink; font.pixelSize:18*k; clip:true; selectByMouse:true; inputMethodHints:Qt.ImhFormattedNumbersOnly}
            }
            Rectangle {
                width:parent.width; height:46*k; radius:10*k; color:accent
                Text {anchors.centerIn:parent; text:"Подключиться по TCP"; color:"white"; font.pixelSize:16*k}
                MouseArea {anchors.fill:parent; onClicked:{ip.focus=false; meter.openHost(ip.text)}}
            }
            Text {width:parent.width; wrapMode:Text.Wrap; color:muted; font.pixelSize:14*k; text:"TCP 18735   ·   DS18B20 на D3\nНа этом ПК — 127.0.0.1\nВ VirtualBox с NAT — 10.0.2.2"}
            Text {text:"Хранилище"; font.pixelSize:19*k; font.bold:true; color:ink}
            Text {width:parent.width; wrapMode:Text.WrapAnywhere; color:muted; font.pixelSize:13*k; text:meter.folder+"\n\nmeasurements.csv\nthermo.sqlite"}
        }
        Text {anchors.bottom:parent.bottom; width:parent.width; elide:Text.ElideRight; font.pixelSize:13*k; color:meter.warning?"#a84820":muted; text:meter.warning||("Записей в SQLite    "+meter.total+"     ·     CSV")}
    }
}

