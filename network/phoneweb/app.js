(() => {
    'use strict';

    const $ = id => document.getElementById(id);

    const joinPanel = $('joinPanel');
    const gamePanel = $('gamePanel');
    const joinForm = $('joinForm');
    const content = $('content');
    const feedback = $('feedback');
    const connectionDot = $('connectionDot');
    const connectionLabel = $('connectionLabel');
    const phaseLabel = $('phaseLabel');
    const timerLabel = $('timer');

    let token = sessionStorage.getItem('quizlixToken') || '';
    let playerName = sessionStorage.getItem('quizlixPlayerName') || '';
    let playerId = Number(sessionStorage.getItem('quizlixPlayerId') || '0');

    let lastSequence = Number(sessionStorage.getItem('quizlixSequence') || '0');
    let currentQuestionId = null;
    let answerLocked = false;
    let voteLocked = false;
    let selectedTactic = '';
    let tacticPlayers = [];
    let pollActive = false;
    let pollTimer = null;

    function makeMessageId() {
        return 'phone-' + Date.now().toString(36) + '-' +
            Math.random().toString(36).slice(2, 12);
    }

    function setConnection(state, label) {
        connectionDot.className = 'dot ' + state;
        connectionLabel.textContent = label;
    }

    function api(path, options = {}) {
        const headers = Object.assign(
            { 'Content-Type': 'application/json' },
            options.headers || {}
        );

        if (token) {
            headers.Authorization = 'Bearer ' + token;
        }

        return fetch(path, Object.assign({}, options, {
            headers,
            cache: 'no-store'
        }));
    }

    async function readJson(response) {
        const data = await response.json().catch(() => ({}));

        if (!response.ok || data.ok === false) {
            throw new Error(data.error || ('Błąd HTTP ' + response.status));
        }

        return data;
    }

    function setScreenMode(mode = 'idle-mode') {
        document.body.classList.remove(
            'idle-mode',
            'category-mode',
            'tactic-mode',
            'target-mode',
            'question-mode'
        );

        document.body.classList.add('session-active', mode);
    }

    function showGame() {
        joinPanel.classList.add('hidden');
        gamePanel.classList.remove('hidden');

        $('playerName').textContent = playerName || 'Gracz';

        renderIdle();
    }

    function showJoin(message = '') {
        document.body.classList.remove(
            'session-active',
            'idle-mode',
            'category-mode',
            'tactic-mode',
            'target-mode',
            'question-mode'
        );

        gamePanel.classList.add('hidden');
        joinPanel.classList.remove('hidden');
        $('joinError').textContent = message;
    }

    function setPhase(name, seconds = null) {
        phaseLabel.textContent = name;
        timerLabel.textContent = Number.isFinite(seconds)
            ? seconds + ' s'
            : '';
    }

    function makeButton(text, className, onClick) {
        const button = document.createElement('button');

        button.type = 'button';
        button.className = className || 'option';
        button.textContent = text;
        button.addEventListener('click', onClick);

        return button;
    }

    function renderIdle() {
        setScreenMode('idle-mode');
        setPhase('');
        feedback.textContent = '';
        content.replaceChildren();

        const brand = document.createElement('div');
        brand.className = 'phone-idle';

        const title = document.createElement('h1');
        title.textContent = 'QUIZLIX';

        brand.append(title);
        content.append(brand);
    }

    async function sendCommand(command) {
        const response = await api('/api/command', {
            method: 'POST',
            body: JSON.stringify(Object.assign({
                v: 1,
                messageId: makeMessageId()
            }, command))
        });

        return readJson(response);
    }

    // Głosowanie na kategorię

    function renderCategories(message) {
        setScreenMode('category-mode');
        voteLocked = false;
        feedback.textContent = '';

        const categories = Array.isArray(message.categories)
            ? message.categories
            : [];

        const voteSeconds = Number(
            message.seconds || message.durationSeconds || 20
        );

        setPhase('', voteSeconds);
        content.replaceChildren();

        const screen = document.createElement('div');
        screen.className = 'category-screen';

        const title = document.createElement('h2');
        title.className = 'selection-heading';
        title.textContent = 'Wybierz kategorię';

        const list = document.createElement('div');
        list.className = 'option-list category-list';

        let counterButton = null;

        categories.slice(0, 4).forEach((category, index) => {
            const id = typeof category === 'string'
                ? category
                : category.id;

            const name = typeof category === 'string'
                ? category
                : (category.name || category.id);

            const button = makeButton(name, 'option category-option', async () => {
                if (voteLocked) return;

                voteLocked = true;

                list.querySelectorAll('button').forEach(item => {
                    item.disabled = true;
                });

                button.classList.add('selected');

                if (counterButton) {
                    counterButton.disabled = false;
                }

                try {
                    await sendCommand({
                        type: 'category_vote',
                        category: id
                    });

                    feedback.textContent = 'Głos został wysłany.';
                } catch (error) {
                    voteLocked = false;

                    list.querySelectorAll('button').forEach(item => {
                        item.disabled = false;
                    });

                    button.classList.remove('selected');

                    if (counterButton) {
                        counterButton.disabled = true;
                    }

                    feedback.textContent = error.message;
                }
            });

            button.dataset.index = String(index + 1);
            list.append(button);
        });

        screen.append(title, list);

        if (
            message.counterAvailable === true ||
            message.allowCounter === true
        ) {
            counterButton = makeButton(
                'UŻYJ KONTRY',
                'counter category-counter',
                async () => {
                    if (!voteLocked || counterButton.disabled) return;

                    counterButton.disabled = true;

                    try {
                        await sendCommand({
                            type: 'counter_used'
                        });

                        feedback.textContent = 'Kontra została wysłana.';
                    } catch (error) {
                        counterButton.disabled = false;
                        feedback.textContent = error.message;
                    }
                }
            );

            counterButton.disabled = true;
            screen.append(counterButton);
        }

        content.append(screen);
    }

    // Wybór zagrywki

    function renderTactics(message) {
        setScreenMode('tactic-mode');
        selectedTactic = '';

        tacticPlayers = (Array.isArray(message.players) ? message.players : [])
            .filter(player => Number(player.id) !== playerId);

        const tactics = Array.isArray(message.tactics)
            ? message.tactics
            : [];

        setPhase('');
        feedback.textContent = '';
        content.replaceChildren();

        const screen = document.createElement('div');
        screen.className = 'tactic-screen';

        const title = document.createElement('h2');
        title.className = 'selection-heading';
        title.textContent = 'Wybierz zagrywkę';

        const list = document.createElement('div');
        list.className = 'tactic-list';

        tactics.slice(0, 3).forEach((tactic, index) => {
            const id = tactic.id || tactic.tacticId;

            const button = makeButton(
                tactic.name || id,
                'option tactic-option',
                () => {
                    selectedTactic = id;

                    list.querySelectorAll('button').forEach(item => {
                        item.classList.remove('selected');
                    });

                    button.classList.add('selected');
                    renderTargets();
                }
            );

            button.dataset.index = String(index + 1);
            list.append(button);
        });

        screen.append(title, list);
        content.append(screen);
    }

    // Wybór przeciwnika

    function renderTargets() {
        setScreenMode('target-mode');
        setPhase('');
        feedback.textContent = '';
        content.replaceChildren();

        const screen = document.createElement('div');
        screen.className = 'target-screen';

        const title = document.createElement('h2');
        title.className = 'selection-heading';
        title.textContent = 'Wybierz przeciwnika';

        const list = document.createElement('div');
        list.className = 'target-list';

        if (tacticPlayers.length === 0) {
            const empty = document.createElement('p');
            empty.className = 'empty-state';
            empty.textContent = 'Brak dostępnych przeciwników.';

            screen.append(title, empty);
            content.append(screen);
            return;
        }

        tacticPlayers.forEach(player => {
            const button = makeButton(
                player.name || ('Gracz ' + player.id),
                'option target-option',
                async () => {
                    button.disabled = true;

                    try {
                        await sendCommand({
                            type: 'tactic_selected',
                            tacticId: selectedTactic,
                            targetPlayerId: Number(player.id)
                        });

                        list.querySelectorAll('button').forEach(item => {
                            item.disabled = true;
                        });

                        feedback.textContent = 'Zagrywka została wysłana.';
                    } catch (error) {
                        button.disabled = false;
                        feedback.textContent = error.message;
                    }
                }
            );

            list.append(button);
        });

        screen.append(title, list);
        content.append(screen);
    }

    // Odpowiedzi na pytanie

    function renderQuestion(message) {
        setScreenMode('question-mode');

        currentQuestionId = Number(message.id ?? message.questionId);
        answerLocked = false;

        const effects = Array.isArray(message.effects)
            ? message.effects
            : [];

        const requiredClicks = effects.includes('multi_click') ? 3 : 1;

        setPhase('Pytanie');
        feedback.textContent = '';
        content.replaceChildren();

        const list = document.createElement('div');
        list.className = 'answer-list';

        const answers = Array.isArray(message.answers)
            ? message.answers.slice(0, 4)
            : [];

        for (let index = 0; index < 4; index++) {
            if (index >= answers.length) {
                const empty = makeButton('—', 'option', () => {});
                empty.disabled = true;
                list.append(empty);
                continue;
            }

            let shown = String(answers[index]);

            if (effects.includes('hidden_letters')) {
                shown = [...shown].map((ch, i) =>
                    (/[A-Za-zĄĆĘŁŃÓŚŹŻąćęłńóśźż]/.test(ch) &&
                    (i + 1) % 4 === 0) ? '＿' : ch
                ).join('');
            }

            if (effects.includes('cover_answer')) {
                shown = [...shown].map((ch, i) =>
                    i < 2 ? '█' : ch
                ).join('');
            }

            let clicks = 0;

            const button = makeButton(
                String.fromCharCode(65 + index) + ' · ' + shown,
                'option',
                async () => {
                    if (answerLocked) return;

                    clicks++;

                    if (clicks < requiredClicks) return;

                    answerLocked = true;

                    list.querySelectorAll('button').forEach(item => {
                        item.disabled = true;
                    });

                    button.classList.add('selected');

                    try {
                        await sendCommand({
                            type: 'answer',
                            questionId: currentQuestionId,
                            answerId: index
                        });
                    } catch (error) {
                        answerLocked = false;

                        list.querySelectorAll('button').forEach(item => {
                            item.disabled = false;
                        });

                        button.classList.remove('selected');
                        feedback.textContent = error.message;
                    }
                }
            );

            list.append(button);
        }

        content.append(list);

        if (effects.includes('fake_delay')) {
            const disruption = document.createElement('div');
            disruption.className = 'distraction-overlay';
            disruption.innerHTML = '<div class="distraction-card"><strong>ZAKŁÓCENIE KONCENTRACJI!</strong><span>Przeciwnik użył zagrywki!</span><span>Przygotuj się do odpowiedzi...</span></div>';
            content.append(disruption);
            window.setTimeout(() => disruption.remove(), 3000);
        }
    }


    function renderQuestionResult(message) {
        answerLocked = true;

        setScreenMode('question-mode');
        setPhase('Wyniki odpowiedzi');

        content.replaceChildren();

        const screen = document.createElement('div');
        screen.className = 'result-screen';

        const correct = message.lastAnswerCorrect === true;
        const hasAnswered = message.hasAnswered === true;

        const title = document.createElement('h2');
        title.textContent = correct
            ? 'Poprawna odpowiedź!'
            : (hasAnswered ? 'Niepoprawna odpowiedź!' : 'Koniec czasu!');

        title.className = correct
            ? 'result-correct'
            : (hasAnswered ? 'result-incorrect' : 'result-timeout');

        screen.append(title);

        const points = document.createElement('p');
        points.textContent =
            (Number(message.pointsGained) > 0 ? '+' : '') +
            Number(message.pointsGained || 0) + ' pkt';

        screen.append(points);

        const totalPoints = document.createElement('p');
        totalPoints.textContent =
            'Łącznie punktów: ' + Number(message.totalPoints || 0);

        screen.append(totalPoints);

        const waiting = document.createElement('p');
        waiting.textContent = 'Kolejna kategoria za chwilę...';

        screen.append(waiting);
        content.append(screen);
    }


    // Obsługa komunikatów serwera

    function processMessage(message) {
        const type = message.type;

        if (type === 'welcome') {
            return;
        }

        if (type === 'players') {
            return;
        }

        if (type === 'game_started') {
            renderIdle();
            return;
        }

        if (
            type === 'category_vote_request' ||
            type === 'category_vote_started'
        ) {
            renderCategories(message);
            return;
        }

        if (type === 'category_vote_result') {
            renderIdle();
            return;
        }

        if (type === 'counter_result') {
            feedback.textContent = message.accepted
                ? 'Kontra została wykorzystana.'
                : (message.reason || 'Nie można użyć kontry.');
            return;
        }

        if (type === 'tactics_available') {
            renderTactics(message);
            return;
        }

        if (type === 'question' || type === 'question_started') {
            renderQuestion(
                message.question && typeof message.question === 'object'
                    ? message.question
                    : message
            );
            return;
        }

        if (type === 'timer') {
            if (document.body.classList.contains('category-mode')) {
                timerLabel.textContent =
                    Math.max(0, Number(message.seconds) || 0) + ' s';
            }

            return;
        }

        if (type === 'question_end') {
            renderQuestionResult(message);
            return;
        }

        if (
            type === 'ranking' ||
            type === 'game_finished' ||
            type === 'game_over'
        ) {
            // renderIdle();
            return;
        }

        if (type === 'error') {
            feedback.textContent =
                message.message || 'Host odrzucił komunikat.';
        }
    }

    // Odbieranie zdarzeń

    async function pollEvents() {
        if (!pollActive || !token) return;

        try {
            playerId = Number(
                sessionStorage.getItem('quizlixPlayerId') || '0'
            );

            const response = await api(
                '/api/events?after=' + encodeURIComponent(lastSequence),
                {
                    method: 'GET',
                    headers: {}
                }
            );

            const data = await readJson(response);

            setConnection('online', 'Połączono');

            for (const event of (data.events || [])) {
                if (Number(event.sequence) > lastSequence) {
                    lastSequence = Number(event.sequence);

                    if (event.message) {
                        processMessage(event.message);
                    }
                }
            }

            sessionStorage.setItem(
                'quizlixSequence',
                String(lastSequence)
            );

        } catch (error) {
            if (error.message.includes('Sesja telefonu wygasła')) {
                pollActive = false;
                token = '';

                sessionStorage.removeItem('quizlixToken');
                sessionStorage.removeItem('quizlixPlayerName');
                sessionStorage.removeItem('quizlixPlayerId');
                sessionStorage.removeItem('quizlixSequence');

                showJoin('Sesja wygasła. Dołącz ponownie.');
                setConnection('', 'Sesja zakończona');
                return;
            }

            setConnection('offline', 'Ponawianie połączenia');
        }

        if (pollActive) {
            pollTimer = window.setTimeout(pollEvents, 500);
        }
    }

    async function startSession() {
        showGame();
        setConnection('online', 'Połączono');

        pollActive = true;
        await pollEvents();
    }

    // Dołączanie do pokoju

    joinForm.addEventListener('submit', async event => {
        event.preventDefault();

        const nickname = $('nickname').value.trim();
        $('joinError').textContent = '';

        if (!nickname) return;

        const submit = joinForm.querySelector('button[type="submit"]');
        submit.disabled = true;

        try {
            const response = await fetch('/api/join', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json'
                },
                body: JSON.stringify({
                    playerName: nickname
                }),
                cache: 'no-store'
            });

            const data = await readJson(response);

            token = data.token;
            playerName = data.playerName;
            playerId = Number(data.playerId) || 0;
            lastSequence = 0;

            sessionStorage.setItem('quizlixToken', token);
            sessionStorage.setItem('quizlixPlayerName', playerName);
            sessionStorage.setItem('quizlixPlayerId', String(playerId));
            sessionStorage.setItem('quizlixSequence', '0');

            await startSession();

        } catch (error) {
            $('joinError').textContent = error.message;
            setConnection('offline', 'Brak połączenia');
        } finally {
            submit.disabled = false;
        }
    });

    // Opuszczanie pokoju

    $('leaveButton').addEventListener('click', async () => {
        try {
            await sendCommand({
                type: 'leave'
            });
        } catch (_) {
            // Sesja mogła już wygasnąć.
        }

        pollActive = false;

        if (pollTimer) {
            window.clearTimeout(pollTimer);
        }

        token = '';
        playerName = '';
        playerId = 0;

        sessionStorage.removeItem('quizlixToken');
        sessionStorage.removeItem('quizlixPlayerName');
        sessionStorage.removeItem('quizlixPlayerId');
        sessionStorage.removeItem('quizlixSequence');

        showJoin();
        setConnection('', 'Rozłączono');
    });

    // Przywracanie sesji

    async function resumeSession() {
        if (!token) {
            showJoin();
            setConnection('', 'Gotowy');
            return;
        }

        try {
            playerId = Number(
                sessionStorage.getItem('quizlixPlayerId') || '0'
            );

            const response = await api(
                '/api/events?after=' + encodeURIComponent(lastSequence),
                {
                    method: 'GET',
                    headers: {}
                }
            );

            await readJson(response);
            await startSession();

        } catch (_) {
            token = '';

            sessionStorage.removeItem('quizlixToken');
            sessionStorage.removeItem('quizlixPlayerName');
            sessionStorage.removeItem('quizlixPlayerId');
            sessionStorage.removeItem('quizlixSequence');

            showJoin('Poprzednia sesja wygasła. Dołącz ponownie.');
            setConnection('', 'Gotowy');
        }
    }

    resumeSession();

})();
