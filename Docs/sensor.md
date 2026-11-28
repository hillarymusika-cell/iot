# Sensor/Pin configuration
The moisture sensor is configured to operated on pin `34` of `Esp32 dev module` though a header approach using a custom user implemented header `pins.h` 
```cpp
namespace pins {
  const int badResponseLed[] = {15};
  const int goodResponseLed[] = {2};
  const int floatPin[] ={25};
  const int moistureSensorPin[] = {34}; 
  const int drainageRelay[] = {26};
  const int irrigationRelay[]={27};
}
```
## Pin explanation
Restive moisture sensor operates on `pin 34`
Reponse `Leds` operate on `pin 15 && pin 2`
Pump actuators operate on  `pin 26 and pin 27`

### Resistive sensor mode of operation
```python
''' Resistive moisture sensors detect changes in the amount of moisture in the soil by \n measuring the resistance:- With increase in the amount of water in the soil, the resistance increases\n thus giving a projection of current that varries according to the amount of mositure within the soil'''
```
## Sensor programming logic
Sample code setup for reading values
```cpp
void setup(){
    Serial.begin(115200);
    pinMode(34, INPUT);
}
void loop(){
  long total = 0;
  for (int i = 0; i < 20; i++) {
    total += analogRead(moistureSensorPin);
    delay(10); //0.01s interval
    } //loop allows attaining of average values thus narrowing down the error range
  int moisture = total/20;
  moisture = constaint(map(moisture,4095,700,100,0),100,0); //constaint() keeps the moisture percentage in 0 to 100 range after linear interpolation using map() preventing anomalies
  Serial.print("Mosture:");
  Serial.println(moisture);
}
```
[View Source code](sensor/moistureSensor/main.ino)

## Sensor error occurance
The calculated error interval of a resistive sensor is +- 0.05 to +- 0.10

## Sensor calibration
Dry value of the sensor is 4095
For the wet value according to the available soil tests, the wet value is estimated to be arround 600.
Note:
    Factores such as faults in the sensor nodes due to rusting, existence of fertilisers
    soil ph among others can affect the readings thus one must determine these intervals
    by testing differnt available soil samples

```drawio width=800
<mxfile>
  <diagram id="C5RBs43oDa-KdzZeNtuy" name="Page-1">
    <mxGraphModel dx="1223" dy="898" grid="1" gridSize="10" guides="1" tooltips="0" connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="827" pageHeight="1169" math="0" shadow="0">
      <root>
        <mxCell id="WIyWlLk6GJQsqaUBKTNV-0" />
        <mxCell id="WIyWlLk6GJQsqaUBKTNV-1" parent="WIyWlLk6GJQsqaUBKTNV-0" />
      </root>
    </mxGraphModel>
  </diagram>
</mxfile>

```

```drawio width=800
<mxfile>
  <diagram id="q8jQTu6cuezp-pm8SjUy" name="Page-1">
    <mxGraphModel>
      <root>
        <mxCell id="0"/>
        <mxCell id="1" parent="0"/>
      </root>
    </mxGraphModel>
  </diagram>
</mxfile>
```

## Sensor flow diagram
flowchart TD
A([Start]) -->B[Read soil moisture]
B -->C[Calculate percentage]
c -->D{Moisture <= IRRIGATION_ON?}
D -- Yes -- E[Turn pump on]
D -- No -- F[Turn pump off]
D -->G[Jsonify data]
G -->H[Post data payload]
H --> I[Await response]
I -->J{Response == 201}
J -- Yes --K[Data created]
J -- No --M[Data not sent ]
J -->B

```drawio width=483
<mxfile>
  <diagram id="C5RBs43oDa-KdzZeNtuy" name="Page-1">
    <mxGraphModel dx="1223" dy="898" grid="1" gridSize="10" guides="1" tooltips="0" connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="827" pageHeight="1169" math="0" shadow="0">
      <root>
        <mxCell id="WIyWlLk6GJQsqaUBKTNV-0" />
        <mxCell id="WIyWlLk6GJQsqaUBKTNV-1" parent="WIyWlLk6GJQsqaUBKTNV-0" />
        <mxCell id="WIyWlLk6GJQsqaUBKTNV-3" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Start" vertex="1">
          <mxGeometry height="40" width="120" x="325" y="84" as="geometry" />
        </mxCell>
        <mxCell id="WIyWlLk6GJQsqaUBKTNV-6" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rhombus;whiteSpace=wrap;html=1;shadow=0;fontFamily=Helvetica;fontSize=12;align=center;strokeWidth=1;spacing=6;spacingTop=-4;" value="is value &amp;lt;=&lt;div&gt;30%&lt;/div&gt;" vertex="1">
          <mxGeometry height="110" width="120" x="325" y="300" as="geometry" />
        </mxCell>
        <mxCell id="WIyWlLk6GJQsqaUBKTNV-7" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Calculate percent" vertex="1">
          <mxGeometry height="40" width="120" x="325" y="219" as="geometry" />
        </mxCell>
        <mxCell id="WIyWlLk6GJQsqaUBKTNV-11" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Build Json payload" vertex="1">
          <mxGeometry height="40" width="120" x="323" y="442" as="geometry" />
        </mxCell>
        <mxCell id="nEPocRJzcGxdsEBGYekB-1" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="WIyWlLk6GJQsqaUBKTNV-3" style="rounded=0;html=1;jettySize=auto;orthogonalLoop=1;fontSize=11;endArrow=block;endFill=0;endSize=8;strokeWidth=1;shadow=0;labelBackgroundColor=none;" target="nEPocRJzcGxdsEBGYekB-0" value="">
          <mxGeometry relative="1" as="geometry">
            <mxPoint x="220" y="120" as="sourcePoint" />
            <mxPoint x="220" y="170" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="nEPocRJzcGxdsEBGYekB-0" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Read value" vertex="1">
          <mxGeometry height="40" width="120" x="325" y="162" as="geometry" />
        </mxCell>
        <mxCell id="nEPocRJzcGxdsEBGYekB-2" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Turn off pump" vertex="1">
          <mxGeometry height="40" width="120" x="503" y="335" as="geometry" />
        </mxCell>
        <mxCell id="nEPocRJzcGxdsEBGYekB-3" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Turn on pump" vertex="1">
          <mxGeometry height="40" width="120" x="140" y="338" as="geometry" />
        </mxCell>
        <mxCell id="FyZoGMB2_3ByCZB7m5SL-0" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Post payload" vertex="1">
          <mxGeometry height="40" width="120" x="325" y="524" as="geometry" />
        </mxCell>
        <mxCell id="FyZoGMB2_3ByCZB7m5SL-1" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Await response" vertex="1">
          <mxGeometry height="40" width="120" x="325" y="606.49" as="geometry" />
        </mxCell>
        <mxCell id="FyZoGMB2_3ByCZB7m5SL-2" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rhombus;whiteSpace=wrap;html=1;shadow=0;fontFamily=Helvetica;fontSize=12;align=center;strokeWidth=1;spacing=6;spacingTop=-4;" value="is res.satus&lt;div&gt;201 ?&lt;/div&gt;" vertex="1">
          <mxGeometry height="123" width="100" x="335" y="697" as="geometry" />
        </mxCell>
        <mxCell id="FyZoGMB2_3ByCZB7m5SL-3" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Interprete response" vertex="1">
          <mxGeometry height="40" width="120" x="166" y="738.5" as="geometry" />
        </mxCell>
        <mxCell id="FyZoGMB2_3ByCZB7m5SL-4" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Print response" vertex="1">
          <mxGeometry height="40" width="120" x="323" y="866" as="geometry" />
        </mxCell>
        <mxCell id="FyZoGMB2_3ByCZB7m5SL-5" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Delay 10s" vertex="1">
          <mxGeometry height="40" width="120" x="323" y="958" as="geometry" />
        </mxCell>
        <mxCell id="FyZoGMB2_3ByCZB7m5SL-6" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=1;whiteSpace=wrap;html=1;fontSize=12;glass=0;strokeWidth=1;shadow=0;" value="Response = Created" vertex="1">
          <mxGeometry height="40" width="120" x="494" y="738.5" as="geometry" />
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-1" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="nEPocRJzcGxdsEBGYekB-0" style="rounded=0;html=1;jettySize=auto;orthogonalLoop=1;fontSize=11;endArrow=block;endFill=0;endSize=8;strokeWidth=1;shadow=0;labelBackgroundColor=none;entryX=0.522;entryY=0.027;entryDx=0;entryDy=0;entryPerimeter=0;exitX=0.514;exitY=0.975;exitDx=0;exitDy=0;exitPerimeter=0;" target="WIyWlLk6GJQsqaUBKTNV-7" value="">
          <mxGeometry relative="1" as="geometry">
            <mxPoint x="378" y="202" as="sourcePoint" />
            <mxPoint x="378" y="240" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-2" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" style="rounded=0;html=1;jettySize=auto;orthogonalLoop=1;fontSize=11;endArrow=block;endFill=0;endSize=8;strokeWidth=1;shadow=0;labelBackgroundColor=none;edgeStyle=orthogonalEdgeStyle;curved=1;curveGeometry=1;" value="">
          <mxGeometry relative="1" as="geometry">
            <mxPoint x="385" y="266" as="sourcePoint" />
            <mxPoint x="385" y="304" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-3" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="WIyWlLk6GJQsqaUBKTNV-6" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;entryX=0.015;entryY=0.621;entryDx=0;entryDy=0;entryPerimeter=0;exitX=0.976;exitY=0.496;exitDx=0;exitDy=0;exitPerimeter=0;" target="nEPocRJzcGxdsEBGYekB-2" value="">
          <mxGeometry relative="1" width="140" x="0.2451" as="geometry">
            <Array as="points">
              <mxPoint x="474.51" y="357.73" />
            </Array>
            <mxPoint x="328" y="281" as="sourcePoint" />
            <mxPoint x="468" y="281" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-5" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="WIyWlLk6GJQsqaUBKTNV-6" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;entryX=0.994;entryY=0.575;entryDx=0;entryDy=0;entryPerimeter=0;exitX=0.001;exitY=0.509;exitDx=0;exitDy=0;exitPerimeter=0;" target="nEPocRJzcGxdsEBGYekB-3" value="">
          <mxGeometry relative="1" width="140" x="-0.054" as="geometry">
            <Array as="points">
              <mxPoint x="327.51" y="358.73" />
            </Array>
            <mxPoint x="295" y="356" as="sourcePoint" />
            <mxPoint x="358" y="361" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-6" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="WIyWlLk6GJQsqaUBKTNV-6" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;exitX=0.48;exitY=0.99;exitDx=0;exitDy=0;exitPerimeter=0;" value="">
          <mxGeometry relative="1" width="140" x="0.2741" as="geometry">
            <Array as="points">
              <mxPoint x="415.51" y="423.73" />
            </Array>
            <mxPoint x="383" y="421" as="sourcePoint" />
            <mxPoint x="385" y="439.24" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-7" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="WIyWlLk6GJQsqaUBKTNV-11" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;entryX=0.541;entryY=0.023;entryDx=0;entryDy=0;entryPerimeter=0;exitX=0.488;exitY=1.002;exitDx=0;exitDy=0;exitPerimeter=0;" target="FyZoGMB2_3ByCZB7m5SL-0" value="">
          <mxGeometry relative="1" width="140" x="0.2559" as="geometry">
            <Array as="points" />
            <mxPoint x="383" y="487" as="sourcePoint" />
            <mxPoint x="446" y="492" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-8" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="FyZoGMB2_3ByCZB7m5SL-0" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;entryX=0.558;entryY=0.077;entryDx=0;entryDy=0;entryPerimeter=0;exitX=0.532;exitY=0.99;exitDx=0;exitDy=0;exitPerimeter=0;" target="FyZoGMB2_3ByCZB7m5SL-1" value="">
          <mxGeometry relative="1" width="140" x="0.2727" as="geometry">
            <Array as="points" />
            <mxPoint x="390" y="572" as="sourcePoint" />
            <mxPoint x="453" y="577" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-9" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="FyZoGMB2_3ByCZB7m5SL-1" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;entryX=0.486;entryY=0.028;entryDx=0;entryDy=0;entryPerimeter=0;" target="FyZoGMB2_3ByCZB7m5SL-2" value="">
          <mxGeometry relative="1" width="140" x="-0.1219" as="geometry">
            <Array as="points">
              <mxPoint x="417.51" y="654.73" />
            </Array>
            <mxPoint x="385" y="652" as="sourcePoint" />
            <mxPoint x="448" y="657" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-10" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="FyZoGMB2_3ByCZB7m5SL-2" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;entryX=0.986;entryY=0.617;entryDx=0;entryDy=0;entryPerimeter=0;exitX=0.016;exitY=0.504;exitDx=0;exitDy=0;exitPerimeter=0;" target="FyZoGMB2_3ByCZB7m5SL-3" value="">
          <mxGeometry relative="1" width="140" x="-0.3293" as="geometry">
            <Array as="points">
              <mxPoint x="323" y="747.49" />
            </Array>
            <mxPoint x="317" y="761" as="sourcePoint" />
            <mxPoint x="380" y="766" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-11" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="FyZoGMB2_3ByCZB7m5SL-2" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;exitX=0.967;exitY=0.495;exitDx=0;exitDy=0;exitPerimeter=0;entryX=0.022;entryY=0.697;entryDx=0;entryDy=0;entryPerimeter=0;" target="FyZoGMB2_3ByCZB7m5SL-6" value="">
          <mxGeometry relative="1" width="140" x="0.998" as="geometry">
            <Array as="points" />
            <mxPoint x="441" y="761" as="sourcePoint" />
            <mxPoint x="479.73" y="763.73" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-12" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="FyZoGMB2_3ByCZB7m5SL-2" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;entryX=0.479;entryY=0.067;entryDx=0;entryDy=0;entryPerimeter=0;exitX=0.517;exitY=0.997;exitDx=0;exitDy=0;exitPerimeter=0;" target="FyZoGMB2_3ByCZB7m5SL-4" value="">
          <mxGeometry relative="1" width="140" x="0.4725" as="geometry">
            <Array as="points">
              <mxPoint x="380.48" y="831.08" />
            </Array>
            <mxPoint x="408" y="846" as="sourcePoint" />
            <mxPoint x="471" y="851" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-13" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="FyZoGMB2_3ByCZB7m5SL-4" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;entryX=0.522;entryY=0.014;entryDx=0;entryDy=0;entryPerimeter=0;exitX=0.522;exitY=1.008;exitDx=0;exitDy=0;exitPerimeter=0;" target="FyZoGMB2_3ByCZB7m5SL-5" value="">
          <mxGeometry relative="1" width="140" x="0.2461" as="geometry">
            <Array as="points">
              <mxPoint x="385.64" y="930.35" />
            </Array>
            <mxPoint x="375" y="923" as="sourcePoint" />
            <mxPoint x="438" y="928" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="xq9-vCG0Icf-qe_SEM0v-15" edge="1" parent="WIyWlLk6GJQsqaUBKTNV-1" source="FyZoGMB2_3ByCZB7m5SL-5" style="edgeStyle=none;orthogonalLoop=1;jettySize=auto;html=1;exitX=1.019;exitY=0.51;exitDx=0;exitDy=0;exitPerimeter=0;entryX=1.002;entryY=0.469;entryDx=0;entryDy=0;entryPerimeter=0;" target="WIyWlLk6GJQsqaUBKTNV-3" value="">
          <mxGeometry relative="1" width="140" x="-0.812" as="geometry">
            <Array as="points">
              <mxPoint x="646.92" y="954.38" />
              <mxPoint x="611.39" y="837.35" />
              <mxPoint x="663.64" y="582.39" />
              <mxPoint x="654.23" y="286.68" />
              <mxPoint x="654.23" y="263.69" />
              <mxPoint x="651.1" y="119.49" />
            </Array>
            <mxPoint x="470" y="972" as="sourcePoint" />
            <mxPoint x="638.56" y="92.32" as="targetPoint" />
          </mxGeometry>
        </mxCell>
        <mxCell id="LHVLo414xDXrs7GhV0Ok-1" parent="WIyWlLk6GJQsqaUBKTNV-1" style="text;html=1;whiteSpace=wrap;strokeColor=none;fillColor=none;align=center;verticalAlign=middle;rounded=0;" value="YES" vertex="1">
          <mxGeometry height="30" width="60" x="263" y="340" as="geometry" />
        </mxCell>
        <mxCell id="LHVLo414xDXrs7GhV0Ok-2" parent="WIyWlLk6GJQsqaUBKTNV-1" style="text;html=1;whiteSpace=wrap;strokeColor=none;fillColor=none;align=center;verticalAlign=middle;rounded=0;" value="YES" vertex="1">
          <mxGeometry height="30" width="60" x="435" y="738.5" as="geometry" />
        </mxCell>
        <mxCell id="LHVLo414xDXrs7GhV0Ok-3" parent="WIyWlLk6GJQsqaUBKTNV-1" style="text;html=1;whiteSpace=wrap;strokeColor=none;fillColor=none;align=center;verticalAlign=middle;rounded=0;" value="NO" vertex="1">
          <mxGeometry height="30" width="60" x="286" y="725" as="geometry" />
        </mxCell>
        <mxCell id="LHVLo414xDXrs7GhV0Ok-4" parent="WIyWlLk6GJQsqaUBKTNV-1" style="text;html=1;whiteSpace=wrap;strokeColor=none;fillColor=none;align=center;verticalAlign=middle;rounded=0;" value="NO" vertex="1">
          <mxGeometry height="30" width="60" x="443" y="332" as="geometry" />
        </mxCell>
      </root>
    </mxGraphModel>
  </diagram>
</mxfile>

```
