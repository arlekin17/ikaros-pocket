// Состояние приложения
let appState = {
    state: 'STATE_MENU',
    selected: 0,
    menuItems: ['CAPTURE', 'CONVERT', 'DECRYPT', 'SCAN', 'FILES', 'BT SCAN']
};

// Инициализация
document.addEventListener('DOMContentLoaded', () => {
    initCarousel();
    setupControls();
    startPolling();
});

// Инициализация карусели
function initCarousel() {
    const carousel = document.getElementById('carousel');
    const indicators = document.getElementById('indicators');
    
    // Создаём элементы карусели
    appState.menuItems.forEach((item, index) => {
        const div = document.createElement('div');
        div.className = 'carousel-item';
        div.id = `item-${index}`;
        div.innerHTML = `<div class="item-text">${item}</div>`;
        carousel.appendChild(div);
        
        // Создаём индикаторы
        const indicator = document.createElement('div');
        indicator.className = 'indicator';
        indicator.id = `indicator-${index}`;
        indicators.appendChild(indicator);
    });
    
    updateCarousel();
}

// Обновление карусели
function updateCarousel() {
    appState.menuItems.forEach((_, index) => {
        const item = document.getElementById(`item-${index}`);
        const indicator = document.getElementById(`indicator-${index}`);
        
        if (index === appState.selected) {
            item.classList.add('active');
            indicator.classList.add('active');
        } else {
            item.classList.remove('active');
            indicator.classList.remove('active');
        }
    });
}

// Настройка кнопок управления
function setupControls() {
    document.getElementById('btn-left').addEventListener('click', () => sendCommand('LEFT'));
    document.getElementById('btn-right').addEventListener('click', () => sendCommand('RIGHT'));
    document.getElementById('btn-enter').addEventListener('click', () => sendCommand('ENTER'));
    document.getElementById('btn-back').addEventListener('click', () => sendCommand('BACK'));
    
    // Клавиатурное управление
    document.addEventListener('keydown', (e) => {
        switch(e.key) {
            case 'ArrowLeft':
                sendCommand('LEFT');
                break;
            case 'ArrowRight':
                sendCommand('RIGHT');
                break;
            case 'Enter':
                sendCommand('ENTER');
                break;
            case 'Escape':
            case 'Backspace':
                sendCommand('BACK');
                break;
        }
    });
}

// Отправка команды на сервер
async function sendCommand(command) {
    try {
        const response = await fetch('/api/command', {
            method: 'POST',
            headers: {
                'Content-Type': 'text/plain'
            },
            body: command
        });
        
        if (response.ok) {
            document.getElementById('status').textContent = `Command: ${command}`;
        }
    } catch (error) {
        console.error('Failed to send command:', error);
        document.getElementById('status').textContent = 'Connection error';
    }
}

// Опрос состояния приложения
async function pollState() {
    try {
        const response = await fetch('/api/state');
        if (response.ok) {
            const data = await response.json();
            
            // Обновляем состояние
            if (data.selected !== undefined) {
                appState.selected = data.selected;
            }
            if (data.menuItems && data.menuItems.length > 0) {
                appState.menuItems = data.menuItems;
            }
            
            updateCarousel();
            document.getElementById('status').textContent = 'Connected';
        }
    } catch (error) {
        console.error('Failed to poll state:', error);
        document.getElementById('status').textContent = 'Disconnected';
    }
}

// Запуск опроса каждые 500мс
function startPolling() {
    setInterval(pollState, 500);
    pollState(); // Первый запрос сразу
}