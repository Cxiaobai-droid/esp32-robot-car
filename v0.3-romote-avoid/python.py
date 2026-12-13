import paho.mqtt.client as mqtt 
def on_message(client,userdata,msg):
    text=msg.payload.decode()
    #print("distance:",distance)
    if msg.topic=="jackie/car/status":
        print("\n","⚠️  ",text)
client=mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
client.on_message=on_message
client.connect("broker.hivemq.com",1883)
client.subscribe("jackie/car/distance")
##v0.3
client.subscribe("jackie/car/status")
client.loop_start()
while True:
    cmd=input("Enter command:")
    client.publish("jackie/car/cmd",cmd)
