This README.md will give a bit more context as to how to set up your devevlopment container.

STEP 1:
    Install Docker Desktop for you OS
        - This may take a few minutes (boost library is fairly large)
        - Make sure that Docker Desktop is open and running on your desktop.
            - You don't have to do anything other than keep it Open.

STEP 2:
    Install the VS Code Extension: `Dev Containers`
        - It's from Microsoft.

STEP 3:
    Clone our repository from https://github.com/k-starkov/FairyPenguinRepository.git
    bash commands:
        ```git clone https://github.com/k-starkov/FairyPenguinRepository.git
        cd FairyPenguinRepository
        code .
        ```
    
STEP 4:
    As soon as the folder opens, it will prompt you:
    "Folder contains a Dev Container configuration file. Reopen folder to develop in a container."

    Click "Reopen in Container"

    NOTE:
        If you miss the pop-up,
        you can just press: `Ctrl + Shift + P` (or `Cmd + Shift + P` on Mac)
        and type **"Dev Containers: Reopen in Container"**, and press Enter.


VS Code will set up your development environment to match our needs.


You should see your terminal change to:
    `vscode ➜ /workspace/backend (main) $ `


<u>**TESTING THE CROW _"HELLO WORLD"_ SIMPLEAPP**</u>
You can run this command to build the project:
    `cmake -B build && cmake --build build`

After it successfully compiles the small Crow _"hello world"_ app
You can run:
    `./build/VibeNestBackend`

Open your browser, and pase this:
`http://localhist:18080`


<u>**TESTING MYSQL**</u>
Enter in command line:
    `mysql -h 127.0.0.1 -u root -p`

You will be prompted with a password.
The password is defined in the _**docker-compose.yml**_ file.

To see the tables, type:
    `SHOW DATABASES;`