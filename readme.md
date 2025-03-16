# Client/Server setup

This program was written with help from both ChatGPT and Github Copilot in the
following ways: Creating an outline of functions program would need (handle_client, etc),
Creating skeleton functions, and general trouble shooting upon run time. Below is a
guide on how to utilize the program.


Step 1: Clone repository to a local machine

Step 2: When repository is cloned, open the terminal on a linux machine

step 3: In the terminal navigate to the repository

step 4: Once in the repository, run "make" in the terminal. 

step 5: Once make is has been run, and the code compiles, to run the server type ./Server 8080 or port of choice into the command line.

Step 6: In a/multiple other seperate terminals(up to 5), run ./Client 127.0.0.1 8080 in the terminal

step 7: You will be presented a choice to send messages to the server. Simply type the message in the client terminals

step 8: To exit as a client, type exit into the terminal and the client will disconnect

step 9: To shutdown the server, type shutdown into the command line.
