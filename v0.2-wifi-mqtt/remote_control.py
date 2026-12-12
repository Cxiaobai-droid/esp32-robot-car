import paho.mqtt.client as mqtt 
def on_message(client,userdata,msg):
    distance=msg.payload.decode()
    #print("distance:",distance)
client=mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
client.on_message=on_message
client.connect("broker.hivemq.com",1883)
client.subscribe("jackie/car/distance")
client.loop_start()
while True:
    cmd=input("Enter command:")
    client.publish("jackie/car/cmd",cmd)
