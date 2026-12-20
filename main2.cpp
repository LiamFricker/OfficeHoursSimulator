#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <time.h> 

#include <gtk/gtk.h>

int NUM_CHAIRS  = 3;
int NUM_STUDENTS = 1;
int TOTAL_TIME = 60;
int help_time_range = 5;
int arrival_time_range = 60;
int simulations = 1;

bool menuing = false;

using namespace std;

sem_t ta_semaphore;               
vector<sem_t> student_semaphore;
pthread_mutex_t chairs_mutex;

int oh_time = 0; 
int ta_sleep = 0;
int nap_time = 0;
vector<int> student_burst;
vector<int> student_complete;
vector<int> student_arrival;

int students_helped = 0;
int waiting_students = 0;
int next_seat = 0;
int next_help = 0;



bool taHelping = false;
vector<int> chair_queue;

void Gtk_Start();

void msleep(int sleeptime){
    usleep(1000*sleeptime);
}

void* timer(void* arg) {
    while (true) {
        oh_time+=10;

        msleep(10);
        if (oh_time >=TOTAL_TIME*10)
            break;
    }
    pthread_exit(NULL);
}

void* student(void* id_ptr) {
    int id = *((int*)id_ptr);
    while (true) {
        if (oh_time >=TOTAL_TIME*10)
            break;

        pthread_mutex_lock(&chairs_mutex);

        if (waiting_students < NUM_CHAIRS) {
            
            chair_queue[(next_seat++) % NUM_CHAIRS] = id;
            waiting_students++;
            pthread_mutex_unlock(&chairs_mutex);
            if (taHelping && waiting_students > 0){
                printf("Student %d is waiting. (%d in waiting room)\n", id+1, waiting_students);
            }
            sem_post(&ta_semaphore);

            //printf("Student %d is getting help from TA.\n", id+1);

            sem_wait(&student_semaphore[id]);

            if (oh_time >=TOTAL_TIME*10)
                pthread_exit(NULL);

            printf("Student %d has received help from TA.\n", id+1);
            break;
        } else {
            printf("Student %d found no available chairs and will try later.\n", id+1);
            pthread_mutex_unlock(&chairs_mutex);
            break;
        }

        if (taHelping && waiting_students > 0){    
            printf("Student %d is programming.\n", id+1);
            int progTime = (rand() % 5 + 1)*10;
            msleep(progTime);
        }
    }
    pthread_exit(NULL);
}

void* ta(void* arg) {
    while (true) {
        //if (oh_time >=TOTAL_TIME)
        //    break;
        //ta_sleep = oh_time;
        sem_wait(&ta_semaphore);
        //nap_time += oh_time - ta_sleep;
        //printf("TA gained nap time: %d. Total naptime = %d\n", oh_time - ta_sleep, nap_time);
        if (oh_time >=TOTAL_TIME*10)
            pthread_exit(NULL);

        while (true) {
            pthread_mutex_lock(&chairs_mutex);

            if (waiting_students == 0) {
                pthread_mutex_unlock(&chairs_mutex);
                printf("TA found no students and goes back to sleep.\n");
                taHelping = false;
                break;
            }
            taHelping = true;
            int student_id = chair_queue[(next_help++) % NUM_CHAIRS];
            waiting_students--;
            pthread_mutex_unlock(&chairs_mutex);

            printf("TA is helping student %d.\n", student_id+1);
            int temp_Otime = oh_time;
            //printf("Help Start Time: %d.\n", temp_Otime);
            int helpTime = (rand() % help_time_range + 1)*10;
            nap_time -= helpTime;
            //printf("Nap Time Remaining:%d.\n", nap_time/10);
            if (helpTime + oh_time >=TOTAL_TIME*10)
                nap_time += helpTime + oh_time - TOTAL_TIME*10;
            student_burst[student_id] = helpTime;
            //printf("Help Time: %d.\n", helpTime);
            msleep(helpTime);

            printf("TA has finished helping student %d.\n", student_id+1);
            //printf("Finish Time: %d.\n", oh_time);
            student_complete[student_id] = temp_Otime+helpTime;
            ++students_helped;
            sem_post(&student_semaphore[student_id]);
            //printf("Help Finish Time: %d.\n", oh_time);
            if (oh_time >=TOTAL_TIME*10)
                break;
        }
    }
    pthread_exit(NULL);
}

int main(int argc, char** argv) {
    if (argc > 2){
        NUM_STUDENTS = atoi(argv[1]);
        if (argc > 3){
            NUM_CHAIRS = atoi(argv[2]);
            if (argc > 4){
                TOTAL_TIME = atoi(argv[3]);
                if (argc > 5){
                    simulations = atoi(argv[4]);
                    if (argc > 6){
                        help_time_range = atoi(argv[5]);
                        if (argc > 7){
                            arrival_time_range = atoi(argv[6]);
                        }   
                    }   
                }   
            }   
        }   
    }
    else{
        gtk_init (&argc, &argv);
        Gtk_Start();

        
    }     
    while (simulations > 0){
        oh_time = 0; 
        ta_sleep = 0;
        nap_time = 0;
        students_helped = 0;
        waiting_students = 0;
        next_seat = 0;
        next_help = 0;
        taHelping = false;
        int students_who_arrived = 0;

        srand (time(NULL));

        printf("Total Students: %d \tTotal Chairs: %d \tTotal Time: %d.\n", NUM_STUDENTS, NUM_CHAIRS, TOTAL_TIME);
        printf("Simulations: %d \tHelp Time Range: %d \tArrival Time Range: %d.\n", simulations--, help_time_range, arrival_time_range);

        nap_time = TOTAL_TIME*10;

        pthread_t ta_thread;
        pthread_t timer_thread;
        vector<pthread_t> student_threads(NUM_STUDENTS);//pthread_t student_threads[NUM_STUDENTS];
        vector<int> student_ids(NUM_STUDENTS); //int student_ids[NUM_STUDENTS];

        vector<sem_t> temp_student_sems(NUM_STUDENTS);
        student_semaphore = temp_student_sems;

        vector<int> temp_student_complete(NUM_STUDENTS,-1);
        student_complete = temp_student_complete;

        vector<int> temp_student_burst(NUM_STUDENTS,-1);
        student_burst = temp_student_burst;

        vector<int> temp_student_arrival(NUM_STUDENTS);
        student_arrival = temp_student_arrival;
        
        vector<int> temp_chair_queue(NUM_CHAIRS);
        chair_queue = temp_chair_queue;

        for (int i = 0; i < NUM_STUDENTS; ++i){
            int temp_arrival_time = (rand() % arrival_time_range)*10;
            //printf("Student %d arrival time is %d.\n", i+1, temp_arrival_time/10);
            student_arrival[i] = temp_arrival_time;
        }

        sort(student_arrival.begin(), student_arrival.end());

        for (int i = 0; i < NUM_STUDENTS; ++i){
            printf("Student %d arrival time is %d.\n", i+1, student_arrival[i]/10);
        }

        sem_init(&ta_semaphore, 0, 0);
        pthread_mutex_init(&chairs_mutex, NULL);
        for (int i = 0; i < NUM_STUDENTS; ++i) {
            sem_init(&student_semaphore[i], 0, 0);
        }

        pthread_create(&ta_thread, NULL, ta, NULL);
        pthread_create(&timer_thread, NULL, timer, NULL);

        sem_post(&ta_semaphore);

        for (int i = 0; i < NUM_STUDENTS; ++i) {
            student_ids[i] = i;
            if(oh_time >=TOTAL_TIME*10) {
                break;
            }
            while (true){
                if(student_arrival[i] > oh_time){
                    msleep(student_arrival[i] - oh_time);
                }
                else{
                    break;
                }
            }
            ++students_who_arrived;
            pthread_create(&student_threads[i], NULL, student, &student_ids[i]);
        }
        pthread_join(timer_thread, NULL);
        printf("Simulation Time Complete.\nWaiting on the TA to finish helping any current students...\n");
        
        //Waking up any sleeping TAs
        sem_post(&ta_semaphore);
        
        pthread_join(ta_thread, NULL);
        printf("TA has completed their job.\n");
        if (waiting_students > 0){
            for(int i = 0; i < waiting_students; i++)
                sem_post(&student_semaphore[chair_queue[(next_help+i) % NUM_CHAIRS]]);
            if (waiting_students > 1)    
                printf("%d students left waiting leave disappointed...\n", waiting_students);
            else
                printf("1 student left waiting leave disappointed...\n");
        }

        for (int i = 0; i < students_who_arrived; ++i) {
            pthread_join(student_threads[i], NULL);
        }
        double avr_burst = 0;
        double avr_wait = 0;
        double avr_turn = 0;

        for (int i = 0; i < students_who_arrived; ++i){
            if (student_complete[i] != -1 && student_burst[i] != -1){
                avr_burst += student_burst[i];
                int temp_turn = ((student_complete[i]) - student_arrival[i])/10;
                //printf("Temp turn %d student_complete[i] %d\n", temp_turn, student_complete[i]-1);
                avr_turn += temp_turn*10;
                avr_wait += temp_turn*10 - student_burst[i];
            }
        }
        for (int i = 0; i < waiting_students; ++i){
            avr_wait += TOTAL_TIME*10 - student_arrival[chair_queue[i]];
        }
        avr_burst *= 0.1/students_helped;
        avr_turn *= 0.1/students_helped;
        avr_wait *= 0.1/(students_helped+waiting_students);

        printf("Total amount of students: %i.\tAverage time needed for help: %f.\n", NUM_STUDENTS, avr_burst);
        printf("Average wait time: %f.\tAverage turnaround time: %f.\n", avr_wait, avr_turn);
        printf("Total amount of students helped: %i.\n", students_helped);
        printf("Total amount of students not helped: %i.\n", NUM_STUDENTS-students_helped);
        printf("Total nap time for TA: %i\n", (nap_time)/10);

        printf("\n");
    }
    
    return 0;
}

GtkWidget *entry, *entry1, *entry2, *entry3, *entry4, *entry5;
GtkWidget *window;
vector<string> arguments(6);
static void enter_callback( GtkWidget *widget,
                            GtkWidget *callback_entry )
{
    const gchar *entry_text;
    entry_text = gtk_entry_get_text (GTK_ENTRY (callback_entry));
    printf ("Entry contents: %s\n", entry_text);
}

static void entry_callback(GtkWidget *widget)
{
    const gchar *entry_text;
    char *temp;
    char *temp2;
    char *temp3;
    char *temp4;
    char *temp5;
    char *temp6;
    entry_text = gtk_entry_get_text (GTK_ENTRY (entry));
    printf ("Students: %s\n", entry_text);
    temp = g_strdup (entry_text);
    //arguments[0] = string(temp);
    entry_text = gtk_entry_get_text (GTK_ENTRY (entry1));
    printf ("Chairs: %s\n", entry_text);
    temp2 = g_strdup (entry_text);
    //arguments[1] = string(temp2);
    entry_text = gtk_entry_get_text (GTK_ENTRY (entry2));
    printf ("Time in minutes: %s\n", entry_text);
    temp3 = g_strdup (entry_text);
    //arguments[2] = string(temp3);
    entry_text = gtk_entry_get_text (GTK_ENTRY (entry3));
    printf ("Simulations Run: %s\n", entry_text);
    temp4 = g_strdup (entry_text);
    //arguments[3] = string(temp4);
    entry_text = gtk_entry_get_text (GTK_ENTRY (entry4));
    printf ("Help Time Range: %s\n", entry_text);
    temp5 = g_strdup (entry_text);
    //arguments[4] = string(temp5);
    entry_text = gtk_entry_get_text (GTK_ENTRY (entry5));
    printf ("Arrival Time Range: %s\n", entry_text);
    temp6 = g_strdup (entry_text);
    //arguments[5] = string(temp6);
    
    NUM_STUDENTS = atoi(temp);
    NUM_CHAIRS = atoi(temp2);
    TOTAL_TIME = atoi(temp3);
    simulations = atoi(temp4);
    help_time_range = atoi(temp5);
    arrival_time_range = atoi(temp6);
    
    delete [] temp;
    delete [] temp2;
    delete [] temp3;
    delete [] temp4;
    delete [] temp5;
    delete [] temp6;
    
}

void Gtk_Start()
{

    
    GtkWidget *vbox, *hbox, *hbox1, *hbox2, *hbox3, *hbox4, *hbox5;
    
    GtkWidget *button, *button1, *button2;
    GtkWidget *frame;
    GtkWidget *label, *label1, *label2, *label3, *label4, *label5, *label6;
    gint tmp_pos;

    //cout << "Arguments: " << argc << endl;
    //cout << "Arguments: " << argv[0] << endl;

    //gtk_init (&argc, &argv);

    /* create a new window */
    window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
    gtk_widget_set_size_request (GTK_WIDGET (window), 800, 600);
    
    gtk_window_set_title (GTK_WINDOW (window), "Office Hours Simulator");
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    
    g_signal_connect_swapped(G_OBJECT(window), "destroy",
    G_CALLBACK(gtk_main_quit), NULL);
    
    
    GtkWidget *layout, *background, *image;
    
    layout = gtk_layout_new(NULL, NULL);
    gtk_container_add (GTK_CONTAINER (window), layout);
    gtk_widget_show(layout);
    
    background = gtk_image_new_from_file("Assets/Menu.png");
    gtk_layout_put(GTK_LAYOUT(layout), background, 0, 0);
    
    vbox = gtk_vbox_new (FALSE, 0);
    gtk_layout_put(GTK_LAYOUT(layout), vbox, 0, 0);
    
    gtk_container_set_border_width (GTK_CONTAINER (vbox), 100); 

    image = gtk_image_new_from_file("Assets/buttondivider.png");
    //gtk_layout_put(GTK_LAYOUT(layout), image, 0, 0);
    gtk_box_pack_start (GTK_BOX (vbox), image, FALSE, FALSE, 0);
    
    
    frame = gtk_frame_new ("Welcome to the Office Hours Simulator");
    label = gtk_label_new ("Please enter what values you wish to modify: ");
    gtk_container_add (GTK_CONTAINER (frame), label);
    gtk_box_pack_start (GTK_BOX (vbox), frame, FALSE, FALSE, 0);

    hbox2 = gtk_hbox_new (FALSE, 0);
    gtk_container_add (GTK_CONTAINER (vbox), hbox2);
    gtk_widget_show (hbox2);

    label1 = gtk_label_new ("Students: \t\t\t");
    gtk_misc_set_alignment (GTK_MISC (label1), 0.0, 0.5);
    gtk_box_pack_start (GTK_BOX (hbox2), label1, TRUE, TRUE, 0);
    gtk_widget_show (label1);

    entry = gtk_entry_new ();
    gtk_entry_set_max_length (GTK_ENTRY (entry), 50);
    g_signal_connect (G_OBJECT (entry), "activate",
		      G_CALLBACK (enter_callback),
		      (gpointer) entry);
    gtk_entry_set_text (GTK_ENTRY (entry), "");
    tmp_pos = GTK_ENTRY (entry)->text_length;
    gtk_editable_insert_text (GTK_EDITABLE (entry), "1", -1, &tmp_pos);
    gtk_editable_select_region (GTK_EDITABLE (entry),
			        0, GTK_ENTRY (entry)->text_length);
    gtk_box_pack_start (GTK_BOX (hbox2), entry, TRUE, TRUE, 0);
    gtk_widget_show (entry);

    hbox = gtk_hbox_new (FALSE, 0);
    gtk_container_add (GTK_CONTAINER (vbox), hbox);
    gtk_widget_show (hbox);

    label2 = gtk_label_new ("Chairs: \t\t\t\t");
    gtk_misc_set_alignment (GTK_MISC (label2), 0.0, 0.5);
    gtk_box_pack_start (GTK_BOX (hbox), label2, TRUE, TRUE, 0);
    gtk_widget_show (label2);

    entry1 = gtk_entry_new ();
    gtk_entry_set_max_length (GTK_ENTRY (entry1), 50);
    g_signal_connect (G_OBJECT (entry1), "activate",
		      G_CALLBACK (enter_callback),
		      (gpointer) entry1);
    gtk_entry_set_text (GTK_ENTRY (entry1), "");
    tmp_pos = GTK_ENTRY (entry1)->text_length;
    gtk_editable_insert_text (GTK_EDITABLE (entry1), "3", -1, &tmp_pos);
    gtk_editable_select_region (GTK_EDITABLE (entry1),
			        0, GTK_ENTRY (entry1)->text_length);
    gtk_box_pack_start (GTK_BOX (hbox), entry1, TRUE, TRUE, 0);
    gtk_widget_show (entry1);

    hbox1 = gtk_hbox_new (FALSE, 0);
    gtk_container_add (GTK_CONTAINER (vbox), hbox1);
    gtk_widget_show (hbox1);

    label3 = gtk_label_new ("Time in minutes: \t\t");
    gtk_misc_set_alignment (GTK_MISC (label3), 0.0, 0.5);
    gtk_box_pack_start (GTK_BOX (hbox1), label3, TRUE, TRUE, 0);
    gtk_widget_show (label3);

    entry2 = gtk_entry_new ();
    gtk_entry_set_max_length (GTK_ENTRY (entry2), 50);
    g_signal_connect (G_OBJECT (entry2), "activate",
		      G_CALLBACK (enter_callback),
		      (gpointer) entry2);
    gtk_entry_set_text (GTK_ENTRY (entry2), "");
    tmp_pos = GTK_ENTRY (entry2)->text_length;
    gtk_editable_insert_text (GTK_EDITABLE (entry2), "60", -1, &tmp_pos);
    gtk_editable_select_region (GTK_EDITABLE (entry2),
			        0, GTK_ENTRY (entry2)->text_length);
    gtk_box_pack_start (GTK_BOX (hbox1), entry2, TRUE, TRUE, 0);
    gtk_widget_show (entry2);

    hbox3 = gtk_hbox_new (FALSE, 0);
    gtk_container_add (GTK_CONTAINER (vbox), hbox3);
    gtk_widget_show (hbox3);

    label4 = gtk_label_new ("Simulations Run: \t\t");
    gtk_misc_set_alignment (GTK_MISC (label4), 0.0, 0.5);
    gtk_box_pack_start (GTK_BOX (hbox3), label4, TRUE, TRUE, 0);
    gtk_widget_show (label4);

    entry3 = gtk_entry_new ();
    gtk_entry_set_max_length (GTK_ENTRY (entry3), 50);
    g_signal_connect (G_OBJECT (entry3), "activate",
		      G_CALLBACK (enter_callback),
		      (gpointer) entry3);
    gtk_entry_set_text (GTK_ENTRY (entry3), "");
    tmp_pos = GTK_ENTRY (entry3)->text_length;
    gtk_editable_insert_text (GTK_EDITABLE (entry3), "1", -1, &tmp_pos);
    gtk_editable_select_region (GTK_EDITABLE (entry3),
			        0, GTK_ENTRY (entry3)->text_length);
    gtk_box_pack_start (GTK_BOX (hbox3), entry3, TRUE, TRUE, 0);
    gtk_widget_show (entry3);

    hbox4 = gtk_hbox_new (FALSE, 0);
    gtk_container_add (GTK_CONTAINER (vbox), hbox4);
    gtk_widget_show (hbox4);

    label5 = gtk_label_new ("Help Time Range: \t\t");
    gtk_misc_set_alignment (GTK_MISC (label5), 0.0, 0.5);
    gtk_box_pack_start (GTK_BOX (hbox4), label5, TRUE, TRUE, 0);
    gtk_widget_show (label5);

    entry4 = gtk_entry_new ();
    gtk_entry_set_max_length (GTK_ENTRY (entry4), 50);
    g_signal_connect (G_OBJECT (entry4), "activate",
		      G_CALLBACK (enter_callback),
		      (gpointer) entry4);
    gtk_entry_set_text (GTK_ENTRY (entry4), "");
    tmp_pos = GTK_ENTRY (entry4)->text_length;
    gtk_editable_insert_text (GTK_EDITABLE (entry4), "5", -1, &tmp_pos);
    gtk_editable_select_region (GTK_EDITABLE (entry4),
			        0, GTK_ENTRY (entry4)->text_length);
    gtk_box_pack_start (GTK_BOX (hbox4), entry4, TRUE, TRUE, 0);
    gtk_widget_show (entry4);

    hbox5 = gtk_hbox_new (FALSE, 0);
    gtk_container_add (GTK_CONTAINER (vbox), hbox5);
    gtk_widget_show (hbox5);

    label6 = gtk_label_new ("Arrival Time Range: \t");
    gtk_misc_set_alignment (GTK_MISC (label6), 0.0, 0.5);
    gtk_box_pack_start (GTK_BOX (hbox5), label6, TRUE, TRUE, 0);
    gtk_widget_show (label6);

    entry5 = gtk_entry_new ();
    gtk_entry_set_max_length (GTK_ENTRY (entry5), 50);
    g_signal_connect (G_OBJECT (entry5), "activate",
		      G_CALLBACK (enter_callback),
		      (gpointer) entry5);
    gtk_entry_set_text (GTK_ENTRY (entry5), "");
    tmp_pos = GTK_ENTRY (entry5)->text_length;
    gtk_editable_insert_text (GTK_EDITABLE (entry5), "60", -1, &tmp_pos);
    gtk_editable_select_region (GTK_EDITABLE (entry5),
			        0, GTK_ENTRY (entry5)->text_length);
    gtk_box_pack_start (GTK_BOX (hbox5), entry5, TRUE, TRUE, 0);
    gtk_widget_show (entry5);                      
    
    button1 = gtk_button_new_with_label("Start");
    g_signal_connect(G_OBJECT (button1), "clicked", G_CALLBACK (entry_callback), 0);
    g_signal_connect_swapped (G_OBJECT (button1), "clicked",
			      G_CALLBACK (gtk_widget_destroy),
			      G_OBJECT (window));
    gtk_box_pack_start (GTK_BOX (vbox), button1, TRUE, TRUE, 0);
    GTK_WIDGET_SET_FLAGS (button1, GTK_CAN_DEFAULT);
    gtk_widget_grab_default (button1);
    
    
    button = gtk_button_new_from_stock (GTK_STOCK_CLOSE);
    g_signal_connect_swapped (G_OBJECT (button), "clicked",
			      G_CALLBACK (gtk_widget_destroy),
			      G_OBJECT (window));
    gtk_box_pack_start (GTK_BOX (vbox), button, TRUE, TRUE, 0);
    GTK_WIDGET_SET_FLAGS (button, GTK_CAN_DEFAULT);
    //gtk_widget_grab_default (button);
    
    
    //gtk_widget_show (window);
    gtk_widget_show_all (window);

    gtk_main();
}