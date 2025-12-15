const ws = new WebSocket(`ws://${window.location.host}`);

// State
let myUsername = "";
let currentRoomId = null;
let isMyTurn = false;

// DOM Elements
const screens = {
    login: document.getElementById('screen-login'),
    lobby: document.getElementById('screen-lobby'),
    waiting: document.getElementById('screen-waiting'),
    game: document.getElementById('screen-game'),
    gameover: document.getElementById('screen-gameover')
};

// Inputs & Buttons
const usernameInput = document.getElementById('username-input');
const btnConnect = document.getElementById('btn-connect');
const btnCreateRoom = document.getElementById('btn-create-room');
const btnJoinRoom = document.getElementById('btn-join-room');
const roomIdInput = document.getElementById('room-id-input');
const guessInput = document.getElementById('guess-input');
const btnGuess = document.getElementById('btn-guess');
const btnRematch = document.getElementById('btn-rematch');
const btnLobby = document.getElementById('btn-lobby');

// Display Elements
const displayUsername = document.getElementById('display-username');
const waitingRoomId = document.getElementById('waiting-room-id');
const gameMyName = document.getElementById('game-my-name');
const gameOppName = document.getElementById('game-opp-name');
const gameMyStatus = document.getElementById('game-my-status');
const gameOppStatus = document.getElementById('game-opp-status');
const gameOppProgress = document.getElementById('game-opp-progress');
const gameCategory = document.getElementById('game-category');
const gameWord = document.getElementById('game-word');
const gameHint = document.getElementById('game-hint');
const turnIndicator = document.getElementById('turn-indicator');
const myGuessesLeft = document.getElementById('my-guesses-left');
const myLettersFound = document.getElementById('my-letters-found');
const gameLog = document.getElementById('game-log');
const keyboardContainer = document.getElementById('keyboard-container');

// Game Over Elements
const gameoverTitle = document.getElementById('gameover-title');
const gameoverWord = document.getElementById('gameover-word');
const gameoverMyLetters = document.getElementById('gameover-my-letters');
const gameoverOppLetters = document.getElementById('gameover-opp-letters');

// Helper: Show Screen
function showScreen(screenName) {
    Object.values(screens).forEach(s => s.classList.add('hidden'));
    screens[screenName].classList.remove('hidden');
    screens[screenName].classList.add('active');
}

// Helper: Log
function log(msg) {
    const p = document.createElement('p');
    p.textContent = msg;
    gameLog.prepend(p);
}

// Helper: Generate Keyboard
function generateKeyboard() {
    keyboardContainer.innerHTML = '';
    const alphabet = "abcdefghijklmnopqrstuvwxyz";
    for (let char of alphabet) {
        const key = document.createElement('div');
        key.classList.add('key');
        key.textContent = char.toUpperCase();
        key.dataset.letter = char;
        key.addEventListener('click', () => {
            if (isMyTurn && !key.classList.contains('used') && !key.classList.contains('correct')) {
                guessInput.value = char;
                submitGuess();
            }
        });
        keyboardContainer.appendChild(key);
    }
}

// Helper: Update Keyboard
function updateKeyboard(guessedLetters, progress) {
    const keys = document.querySelectorAll('.key');
    const progressLower = progress.toLowerCase();
    
    keys.forEach(key => {
        const letter = key.dataset.letter;
        
        // Reset classes first
        key.classList.remove('correct', 'used');
        
        if (progressLower.includes(letter)) {
            key.classList.add('correct');
        } else if (guessedLetters.includes(letter)) {
            key.classList.add('used');
        }
    });
}

// WebSocket Events
ws.onopen = () => {
    console.log('Connected to Web Server');
};

ws.onmessage = (event) => {
    try {
        const data = JSON.parse(event.data);
        handleMessage(data);
    } catch (e) {
        console.error('Failed to parse message:', event.data);
    }
};

function handleMessage(data) {
    console.log('Received:', data);

    if (data.type === 'WELCOME') {
        // Do not go to lobby yet. Wait for user to enter name.
        console.log("Connected to server.");
    } 
    else if (data.type === 'INFO') {
        if (data.message && data.message.startsWith("hello ")) {
             showScreen('lobby');
             displayUsername.textContent = myUsername;
        }
        log(data.message);
    }
    else if (data.type === 'ROOM_CREATED') {
        currentRoomId = data.room;
        waitingRoomId.textContent = currentRoomId;
        showScreen('waiting');
    } 
    else if (data.type === 'ROOM_JOINED') {
        currentRoomId = data.room;
        waitingRoomId.textContent = currentRoomId;
        showScreen('waiting');
    }
    else if (data.type === 'GAME_START') {
        // Initialize Game
        gameCategory.textContent = data.category;
        gameHint.textContent = "Hint: " + data.hint;
        gameWord.textContent = "_ ".repeat(data.word_length);
        
        // Set names
        gameMyName.textContent = data.you || myUsername;
        gameOppName.textContent = data.opponent || "Opponent";
        
        // Reset stats
        myGuessesLeft.textContent = data.word_guesses;
        myLettersFound.textContent = 0;
        
        // Initial opponent stats
        if (gameOppProgress) {
            gameOppProgress.textContent = `Found: 0 / ${data.total_letters}`;
        }

        // Determine turn
        isMyTurn = (data.first_player === (data.you || myUsername));
        updateTurnUI();
        
        generateKeyboard(); // Initialize keyboard
        
        showScreen('game');
        log("Game Started! Category: " + data.category);
    }
    else if (data.type === 'TURN') {
        updateGameState(data);
        showScreen('game');
    }
    else if (data.type === 'GAME_OVER') {
        showGameOver(data);
    }
    else if (data.type === 'REMATCH_DECLINED') {
        alert("Rematch declined or timed out.");
        showScreen('lobby');
    }
    else if (data.type === 'ERROR') {
        alert(data.message || 'An error occurred');
    }
    else if (data.message) {
        // Generic message handler
        // If we receive INFO but it's not the hello message (handled above), log it
        if (data.type !== 'INFO') {
            log(data.message);
        }
    }
}

function updateGameState(data) {
    isMyTurn = data.your_turn === 1;
    
    // Update Names
    gameMyName.textContent = data.player || myUsername;
    gameOppName.textContent = data.opponent || "Opponent";

    updateTurnUI();

    // Update Board
    // Improve spacing: Replace spaces in the progress string with a special spacer
    // The server sends "N_d_n_ L_str_" (with spaces for word breaks)
    // We want to display it as "N _ d _ n _   L _ s t r _" but with clearer word separation
    
    const rawProgress = data.progress;
    let displayHtml = "";
    
    for (let char of rawProgress) {
        if (char === ' ') {
            displayHtml += '<span class="word-spacer">&nbsp;&nbsp;&nbsp;</span>';
        } else {
            displayHtml += `<span class="char">${char}</span> `;
        }
    }
    gameWord.innerHTML = displayHtml;

    myGuessesLeft.textContent = data.guesses_left;
    myLettersFound.textContent = data.letters_found;
    
    // Update Opponent Stats
    if (gameOppProgress) {
        gameOppProgress.textContent = `Found: ${data.opponent_letters} / ${data.total_letters}`;
    }
    
    // Update Keyboard
    if (data.guessed_letters) {
        updateKeyboard(data.guessed_letters, data.progress);
    }
}

function updateTurnUI() {
    // Update Status
    if (isMyTurn) {
        turnIndicator.textContent = "IT'S YOUR TURN!";
        turnIndicator.style.color = "var(--primary-blue)";
        gameMyStatus.textContent = "Thinking...";
        gameOppStatus.textContent = "Waiting...";
        guessInput.disabled = false;
        btnGuess.disabled = false;
        guessInput.focus();
    } else {
        turnIndicator.textContent = "Opponent's Turn";
        turnIndicator.style.color = "var(--text-light)";
        gameMyStatus.textContent = "Waiting...";
        gameOppStatus.textContent = "Thinking...";
        guessInput.disabled = true;
        btnGuess.disabled = true;
    }
}

function showGameOver(data) {
    showScreen('gameover');
    if (data.status === 'win') {
        gameoverTitle.textContent = "PANALO KA! (You Won!)";
        gameoverTitle.style.color = "var(--success)";
    } else if (data.status === 'lose') {
        gameoverTitle.textContent = "TALO! (You Lost)";
        gameoverTitle.style.color = "var(--error)";
    } else {
        gameoverTitle.textContent = "TABLA! (Draw)";
        gameoverTitle.style.color = "var(--primary-blue)";
    }

    gameoverWord.textContent = data.word;
    gameoverMyLetters.textContent = data.your_letters;
    gameoverOppLetters.textContent = data.opponent_letters;
}

// Actions
btnConnect.addEventListener('click', () => {
    const name = usernameInput.value.trim();
    if (name) {
        myUsername = name;
        ws.send(JSON.stringify({ op: 'HELLO', user: name }));
    }
});

btnCreateRoom.addEventListener('click', () => {
    ws.send(JSON.stringify({ op: 'CREATE_ROOM' }));
});

btnJoinRoom.addEventListener('click', () => {
    const id = roomIdInput.value.trim();
    if (id) {
        ws.send(JSON.stringify({ op: 'JOIN_ROOM', room: parseInt(id) }));
    }
});

btnGuess.addEventListener('click', submitGuess);
guessInput.addEventListener('keypress', (e) => {
    if (e.key === 'Enter') submitGuess();
});

function submitGuess() {
    const val = guessInput.value.trim();
    if (!val) return;

    if (val.length === 1) {
        ws.send(JSON.stringify({ op: 'TURN', letter: val.toLowerCase(), word: "" }));
    } else {
        ws.send(JSON.stringify({ op: 'TURN', letter: "", word: val }));
    }
    guessInput.value = '';
}

btnRematch.addEventListener('click', () => {
    ws.send(JSON.stringify({ op: 'REMATCH' }));
    btnRematch.disabled = true;
    btnRematch.textContent = "Waiting for opponent...";
});

btnLobby.addEventListener('click', () => {
    showScreen('lobby');
});
