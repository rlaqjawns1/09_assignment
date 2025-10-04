// Arduino pin assignment
#define PIN_LED 9
#define PIN_TRIG 12
#define PIN_ECHO 13

// configurable parameters
#define SND_VEL 346.0      // sound velocity at 24 celsius degree (unit: m/sec)
#define INTERVAL 25        // sampling interval (unit: msec)
#define PULSE_DURATION 10  // ultra-sound Pulse Duration (unit: usec)
#define _DIST_MIN 100      // minimum distance to be measured (unit: mm)
#define _DIST_MAX 300      // maximum distance to be measured (unit: mm)

#define TIMEOUT ((INTERVAL / 2) * 1000.0) // maximum echo waiting time (unit: usec)
#define SCALE (0.001 * 0.5 * SND_VEL)     // coefficent to convert duration to distance

// Median filter parameters
#define MEDIAN_SAMPLES 30 // Number of samples to use for the median filter , 이 코드를 수정하면 N 값을 바꿀 수 있음.

// global variables
unsigned long last_sampling_time;   // unit: msec
float dist_raw_samples[MEDIAN_SAMPLES]; // Array to store recent valid distance samples
int sample_index = 0; // Index for the circular buffer

void setup() {
  // initialize GPIO pins
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  // initialize serial port
  Serial.begin(57600);
}

// Function to find the median of an array of floats
float findMedian(float arr[], int n) {
  // Sort the array (using a simple bubble sort)
  for (int i = 0; i < n - 1; i++) {
    for (int j = 0; j < n - i - 1; j++) {
      if (arr[j] > arr[j + 1]) {
        float temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
      }
    }
  }

  // Return the median
  if (n % 2 == 0) {
    return (arr[n / 2 - 1] + arr[n / 2]) / 2.0;
  } else {
    return arr[n / 2];
  }
}

void loop() {
  float dist_raw, dist_median;

  // Wait until the next sampling time.
  if (millis() < last_sampling_time + INTERVAL)
    return;

  // Get a distance reading from the USS
  dist_raw = USS_measure(PIN_TRIG, PIN_ECHO);

  // Apply range filter and store valid samples in the array
  // We only consider readings within the desired range.
  if ((dist_raw >= _DIST_MIN) && (dist_raw <= _DIST_MAX)) {
    dist_raw_samples[sample_index] = dist_raw;
    sample_index = (sample_index + 1) % MEDIAN_SAMPLES;
  }
  
  // Create a temporary array to pass to the median function
  // This is a defensive programming practice to avoid modifying the original array
  float temp_samples[MEDIAN_SAMPLES];
  for (int i = 0; i < MEDIAN_SAMPLES; i++) {
    temp_samples[i] = dist_raw_samples[i];
  }

  // Calculate the median of the stored samples
  dist_median = findMedian(temp_samples, MEDIAN_SAMPLES);

  // Output the distance to the serial port
  Serial.print("raw:"); Serial.print(min(dist_raw, _DIST_MAX + 100));
  Serial.print(",median:"); Serial.print(min(dist_median, _DIST_MAX + 100));
  Serial.println("");

  // Control the LED based on the median filtered distance
  if ((dist_median < _DIST_MIN) || (dist_median > _DIST_MAX))
    digitalWrite(PIN_LED, 1);     // LED OFF
  else
    digitalWrite(PIN_LED, 0);     // LED ON

  // Update last sampling time
  last_sampling_time += INTERVAL;
}

// get a distance reading from USS. return value is in millimeter.
float USS_measure(int TRIG, int ECHO)
{
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(PULSE_DURATION);
  digitalWrite(TRIG, LOW);

  return pulseIn(ECHO, HIGH, TIMEOUT) * SCALE; // unit: mm
}
