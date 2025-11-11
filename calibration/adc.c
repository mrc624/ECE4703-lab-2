#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <fcntl.h>
#include <jack/jack.h>
#include <stdbool.h>

jack_port_t *input_port_left;
jack_port_t *output_port_left;
jack_port_t *input_port_right;
jack_port_t *output_port_right;
jack_client_t *client;

// OPTIONAL CODE TO ADD HERE:
// scan keyboard to control reset of min/max recorded
void init_keyboard() {
    struct termios term;
    tcgetattr(STDIN_FILENO, &term);
    term.c_lflag &= ~(ICANON | ECHO); 
    tcsetattr(STDIN_FILENO, TCSANOW, &term);    
    fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK); // Set non-blocking read
}

void reset_keyboard() {
    struct termios term;
    tcgetattr(STDIN_FILENO, &term);
    term.c_lflag |= ICANON | ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &term);
}

int key_pressed() {
    int ch = getchar();
    if (ch != EOF) {
      // ungetc(ch, stdin); // Put it back for later use
        return 1;
    }
    return 0;
}

float leftmax = 0;
float rightmax = 0;
float leftmin = 0;
float rightmin = 0;

void Set_Max_Min(float val, bool right_side)
{
  if (val > (right_side ? rightmax : leftmax))
  {
    if (right_side)
    {
      rightmax = val;
      fprintf (stderr, "\nNew Right Max: %f", val);
    }
    else
    {
      leftmax = val;
      fprintf (stderr, "\nNew Left Max: %f", val);
    }
  }

  if (val < (right_side ? rightmin : leftmin))
  {
    if (right_side)
    {
      rightmin = val;
      fprintf (stderr, "\nNew Right Min: %f", val);
    }
    else
    {
      leftmin = val;
      fprintf (stderr, "\nNew Left Min: %f", val);
    }
  }
}

int process (jack_nframes_t nframes, void *arg) {
  /*if (key_pressed())  code was blocking adn was commented out
  {
    leftmax = 0;
    rightmax = 0;
    leftmin = 0;
    rightmin = 0;
  }*/
  
  jack_default_audio_sample_t *in, *out;
  
  in = jack_port_get_buffer (input_port_left, nframes);
  out = jack_port_get_buffer (output_port_left, nframes);

  // CODE TO ADD HERE
  // loop over the left input buffer and keep track of the minimum and maximum
  for (int i = 0; i < nframes; i++)
  {
    Set_Max_Min(in[i], false);
  }

  memcpy (out, in,
          sizeof (jack_default_audio_sample_t) * nframes);
  
  in = jack_port_get_buffer (input_port_right, nframes);
  out = jack_port_get_buffer (output_port_right, nframes);

  // CODE TO ADD HERE
  // loop over the right input buffer and keep track of the minimum and maximum
  for (int i = 0; i < nframes; i++)
  {
    Set_Max_Min(in[i], true);
  }
  
  memcpy (out, in,
          sizeof (jack_default_audio_sample_t) * nframes);

  // CODE TO ADD HERE
  // if any maximum of mimimum has changed, print it to the screen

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
