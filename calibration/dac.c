#define SAMPLING_FREQ 48000.0f
#define AMPLITUDE_V 1.0f    
#define MAX_V (AMPLITUDE_V)   
#define MIN_V (-AMPLITUDE_V) 

#define SAMPLES_PER_PERIOD(freq) (SAMPLING_FREQ / (freq)) 
#define SAMPLES_PER_HALF_PERIOD(freq) ((SAMPLES_PER_PERIOD(freq)) / 2.0f) 
#define INCREMENT(freq) ((MAX_V - MIN_V) / (SAMPLES_PER_HALF_PERIOD(freq))) 
#define JACK_ADJUST(x) (((x) / AMPLITUDE_V) * 2.5f)

#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <fcntl.h>

#include <jack/jack.h>

jack_port_t *input_port_left;
jack_port_t *output_port_left;
jack_port_t *input_port_right;
jack_port_t *output_port_right;
jack_client_t *client;

// OPTIONAL CODE TO ADD HERE
// scan keyboard functions which allow you to control the amplitude
float triangle1_val = MIN_V;
int direction1 = 1; // 1 = up, -1 = down

float Generate_Triangle_1khz()
{
  triangle1_val += direction1 * INCREMENT(1000.0f);

  if (triangle1_val >= MAX_V) 
  {
    triangle1_val = MAX_V; 
    direction1 = -1;
  }
  if (triangle1_val <= MIN_V)
  {
    triangle1_val = MIN_V; 
    direction1 = 1;
  }
  return triangle1_val;
}

int process (jack_nframes_t nframes, void *arg) {
  jack_default_audio_sample_t *outleft, *outright;

  int i;
  outleft = jack_port_get_buffer (output_port_left, nframes);
  for (i=0; i<nframes; i++) {

    // CODE TO ADD HERE
    // integrate a waveform generation (eg triangle wave)
    // with controllable amplitude
    outleft[i] = JACK_ADJUST(Generate_Triangle_1khz());
  }
  
  outright = jack_port_get_buffer (output_port_right, nframes);
  for (i=0; i<nframes; i++) {
    outright[i] = outleft[i];
  }

  return 0;
}

void jack_shutdown (void *arg) {
        exit (1);
}

int main (int argc, char *argv[]) {
  const char **ports;
  const char *client_name = "simple";
  const char *server_name = NULL;
  jack_options_t options = JackNullOption;
  jack_status_t status;

  client = jack_client_open (client_name, options, &status, server_name);
  if (client == NULL) {
    fprintf (stderr, "jack_client_open() failed, status = 0x%2.0x\n", status);
    if (status & JackServerFailed) {
      fprintf (stderr, "Unable to connect to JACK server\n");
    }
    exit (1);
  }
  if (status & JackServerStarted) {
    fprintf (stderr, "JACK server started\n");
  }
  if (status & JackNameNotUnique) {
    client_name = jack_get_client_name(client);
    fprintf (stderr, "unique name `%s' assigned\n", client_name);
  }

  jack_set_process_callback (client, process, 0);
  jack_on_shutdown (client, jack_shutdown, 0);

  printf ("engine sample rate: %" PRIu32 "\n", jack_get_sample_rate (client));

  input_port_left = jack_port_register (client, "input_left",
                                   JACK_DEFAULT_AUDIO_TYPE,
                                   JackPortIsInput, 0);
  output_port_left = jack_port_register (client, "output_left",
                                    JACK_DEFAULT_AUDIO_TYPE,
                                    JackPortIsOutput, 0);
  input_port_right = jack_port_register (client, "input_right",
                                   JACK_DEFAULT_AUDIO_TYPE,
                                   JackPortIsInput, 0);
  output_port_right = jack_port_register (client, "output_right",
                                    JACK_DEFAULT_AUDIO_TYPE,
                                    JackPortIsOutput, 0);

  if ((input_port_left == NULL) || (output_port_left == NULL) ||
      (input_port_right == NULL) || (output_port_right == NULL)) {
    fprintf(stderr, "no more JACK ports available\n");
    exit (1);
  }

  if (jack_activate (client)) {
    fprintf (stderr, "cannot activate client");
    exit (1);
  }

  while (1)
    sleep(10);

  jack_client_close (client);
  
  exit (0);
}
