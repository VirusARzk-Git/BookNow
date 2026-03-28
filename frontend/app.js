// BookNow Frontend
const API_URL = 'http://localhost:3847/api';

// Generate unique session ID
const SESSION_ID = 'session_' + Math.random().toString(36).substr(2, 9);

let movies = [];
let shows = [];
let currentShow = null;
let selectedSeats = [];
let selectedMovieId = null;
let lockTimerInterval = null;
let lockTimeRemaining = 300; // 5 minutes in seconds
let lockStartTime = null; // Timestamp when lock started
const LOCK_DURATION = 300; // 5 minutes in seconds

// ============== Initialize ==============
document.addEventListener('DOMContentLoaded', () => {
    logMessage('Session started: ' + SESSION_ID, 'info');
    checkConnection();
    loadMovies();
});

// Update timer immediately when tab becomes visible again
// Disabled temporarily - was causing issues with alerts
// document.addEventListener('visibilitychange', () => {
//     if (!document.hidden && lockStartTime && lockTimerInterval) {
//         const elapsed = Math.floor((Date.now() - lockStartTime) / 1000);
//         lockTimeRemaining = Math.max(0, LOCK_DURATION - elapsed);
//         updateTimerDisplay();
//         
//         if (lockTimeRemaining <= 0) {
//             clearInterval(lockTimerInterval);
//             lockTimerInterval = null;
//             logMessage('Lock timer expired!', 'error');
//             alert('Timeout due to inactivity. Please try again.');
//             cancelPayment();
//         }
//     }
// });

// ============== API Calls ==============
async function checkConnection() {
    const statusEl = document.getElementById('connection-status');
    const statusText = statusEl.querySelector('.status-text');
    
    try {
        const res = await fetch(`${API_URL}/health`);
        if (res.ok) {
            statusEl.className = 'connection-status connected';
            statusText.textContent = 'Connected to Backend';
            logMessage('Connected to server', 'success');
        }
    } catch (e) {
        statusEl.className = 'connection-status disconnected';
        statusText.textContent = 'Server offline';
        logMessage('Server connection failed', 'error');
    }
}

async function loadMovies() {
    try {
        const res = await fetch(`${API_URL}/movies`);
        movies = await res.json();
        renderMovies();
    } catch (e) {
        logMessage('Failed to load movies', 'error');
    }
}

async function loadShows(movieId) {
    try {
        const res = await fetch(`${API_URL}/shows?movieId=${movieId}`);
        shows = await res.json();
        renderShows();
    } catch (e) {
        logMessage('Failed to load shows', 'error');
    }
}

async function loadSeats(showId, preserveSelection = false) {
    try {
        const res = await fetch(`${API_URL}/shows/${showId}/seats`);
        currentShow = await res.json();
        renderSeats(preserveSelection);
        logMessage(`Loaded seat map for show ${showId}`, 'info');
    } catch (e) {
        logMessage('Failed to load seats', 'error');
    }
}

async function lockSeats() {
    if (selectedSeats.length === 0) {
        console.log('No seats selected');
        return false;
    }
    
    showLoading('Locking seats...');
    logMessage(`Attempting to lock seats: ${selectedSeats.join(', ')}`, 'lock');
    
    try {
        const res = await fetch(`${API_URL}/shows/${currentShow.id}/lock`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({
                seatIds: selectedSeats,
                sessionId: SESSION_ID
            })
        });
        
        console.log('Lock response status:', res.status);
        const data = await res.json();
        console.log('Lock response data:', data);
        hideLoading();
        
        if (data.success) {
            logMessage(`Seats locked successfully!`, 'success');
            return true;
        } else {
            logMessage(`Lock failed: ${data.message}`, 'error');
            alert('Some seats were taken by another user! Please select different seats.');
            await loadSeats(currentShow.id);
            return false;
        }
    } catch (e) {
        console.error('Lock error:', e);
        hideLoading();
        logMessage('Lock request failed', 'error');
        return false;
    }
}

async function confirmBooking() {
    showLoading('Processing payment...');
    logMessage('Processing payment (simulated 2s delay)...', 'info');
    
    try {
        const res = await fetch(`${API_URL}/shows/${currentShow.id}/book`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({
                seatIds: selectedSeats,
                sessionId: SESSION_ID
            })
        });
        
        const data = await res.json();
        hideLoading();
        
        if (data.success) {
            logMessage(`Booking confirmed! ID: ${data.bookingId}`, 'success');
            showConfirmation(data.bookingId, selectedSeats, data.totalAmount);
        } else {
            logMessage(`Booking failed: ${data.message}`, 'error');
            alert('Booking failed! ' + data.message);
            await loadSeats(currentShow.id);
        }
    } catch (e) {
        hideLoading();
        logMessage('Booking request failed', 'error');
    }
}

async function unlockSeats() {
    if (selectedSeats.length === 0) return;
    
    try {
        await fetch(`${API_URL}/shows/${currentShow.id}/unlock`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({
                seatIds: selectedSeats,
                sessionId: SESSION_ID
            })
        });
        logMessage('Released locked seats', 'info');
    } catch (e) {
        console.error('Failed to unlock seats');
    }
}

// ============== Rendering ==============
function renderMovies() {
    const grid = document.getElementById('movies-grid');
    grid.innerHTML = movies.map(movie => `
        <div class="movie-card" onclick="selectMovie(${movie.id})">
            <h3>${movie.title}</h3>
            <div class="genre">${movie.genre}</div>
            <div class="duration">${movie.durationMins} mins</div>
        </div>
    `).join('');
}

function renderShows() {
    const list = document.getElementById('shows-list');
    const movie = movies.find(m => m.id === selectedMovieId);
    
    document.getElementById('selected-movie-title').textContent = movie.title + ' - Shows';
    
    list.innerHTML = shows.map(show => `
        <div class="show-card" onclick="selectShow(${show.id})">
            <div class="show-info">
                <h4>${show.theatreName}</h4>
                <span class="time-badge">${show.time}</span>
            </div>
            <div class="show-date">${show.date}</div>
        </div>
    `).join('');
}

function renderSeats(preserveSelection = false) {
    const grid = document.getElementById('seats-grid');
    const show = shows.find(s => s.id === currentShow.id);
    
    document.getElementById('selected-show-title').textContent = 
        `${movies.find(m => m.id === show.movieId).title} - ${show.theatreName} - ${show.time}`;
    
    // Only clear selection when not preserving (e.g., changing shows, not refreshing)
    if (!preserveSelection) {
        selectedSeats = [];
        updateSummary();
    }
    
    // Filter out any selected seats that are no longer available
    const availableSeatIds = currentShow.seats.flat().filter(s => s.status === 'AVAILABLE').map(s => s.id);
    selectedSeats = selectedSeats.filter(id => availableSeatIds.includes(id));
    updateSummary();
    
    grid.innerHTML = currentShow.seats.map((row, rowIdx) => {
        const rowLabel = String.fromCharCode(65 + rowIdx);
        return `
            <div class="seat-row">
                <span class="row-label">${rowLabel}</span>
                ${row.map(seat => {
                    let statusClass = seat.status.toLowerCase();
                    let premium = seat.price > 200 ? 'premium' : '';
                    let isSelected = selectedSeats.includes(seat.id) ? 'selected' : '';
                    let clickable = seat.status === 'AVAILABLE' ? `onclick="toggleSeat('${seat.id}', ${seat.price})"` : '';
                    return `<button class="seat ${statusClass} ${premium} ${isSelected}" ${clickable} data-id="${seat.id}">${seat.id.slice(1)}</button>`;
                }).join('')}
                <span class="row-label">${rowLabel}</span>
            </div>
        `;
    }).join('');
}

// ============== Navigation ==============
function selectMovie(movieId) {
    selectedMovieId = movieId;
    loadShows(movieId);
    showSection('shows-section');
}

function selectShow(showId) {
    loadSeats(showId);
    showSection('seats-section');
}

function goBack(section) {
    if (section === 'movies') {
        unlockSeats();
        selectedSeats = [];
        showSection('movies-section');
    } else if (section === 'shows') {
        unlockSeats();
        selectedSeats = [];
        showSection('shows-section');
    }
}

function showSection(sectionId) {
    document.querySelectorAll('.section').forEach(s => s.classList.add('hidden'));
    document.getElementById(sectionId).classList.remove('hidden');
}

// ============== Seat Selection ==============
function toggleSeat(seatId, price) {
    const seatEl = document.querySelector(`.seat[data-id="${seatId}"]`);
    
    if (selectedSeats.includes(seatId)) {
        selectedSeats = selectedSeats.filter(s => s !== seatId);
        seatEl.classList.remove('selected');
        seatEl.classList.add('available');
        logMessage(`Deselected seat ${seatId}`, 'info');
    } else {
        selectedSeats.push(seatId);
        seatEl.classList.remove('available');
        seatEl.classList.add('selected');
        logMessage(`Selected seat ${seatId} (₹${price})`, 'info');
    }
    
    updateSummary();
}

function updateSummary() {
    const seatsListEl = document.getElementById('selected-seats-list');
    const totalEl = document.getElementById('total-amount');
    const bookBtn = document.getElementById('book-btn');
    
    if (selectedSeats.length === 0) {
        seatsListEl.textContent = 'None';
        totalEl.textContent = '₹0';
        bookBtn.disabled = true;
    } else {
        seatsListEl.textContent = selectedSeats.join(', ');
        
        let total = 0;
        for (let seatId of selectedSeats) {
            for (let row of currentShow.seats) {
                for (let seat of row) {
                    if (seat.id === seatId) total += seat.price;
                }
            }
        }
        totalEl.textContent = '₹' + total;
        bookBtn.disabled = false;
    }
}

// ============== Booking Flow ==============
async function proceedToBook(event) {
    if (event) {
        event.preventDefault();
        event.stopPropagation();
    }
    
    try {
        const locked = await lockSeats();
        if (locked) {
            showPaymentConfirmation();
        }
    } catch (e) {
        console.error('Error in proceedToBook:', e);
        logMessage('Error processing booking', 'error');
    }
    return false;
}

function showPaymentConfirmation() {
    // Populate payment summary
    const show = shows.find(s => s.id === currentShow.id);
    const movie = movies.find(m => m.id === show.movieId);
    
    document.getElementById('payment-movie').textContent = movie.title;
    document.getElementById('payment-theatre').textContent = show.theatreName;
    document.getElementById('payment-time').textContent = show.time;
    document.getElementById('payment-date').textContent = show.date;
    document.getElementById('payment-seats').textContent = selectedSeats.join(', ');
    
    // Calculate total
    let total = 0;
    for (let seatId of selectedSeats) {
        for (let row of currentShow.seats) {
            for (let seat of row) {
                if (seat.id === seatId) total += seat.price;
            }
        }
    }
    document.getElementById('payment-total').textContent = '₹' + total;
    
    // Start lock timer (5 minutes)
    startLockTimer();
    
    showSection('payment-section');
    logMessage('Showing payment confirmation - seats locked', 'info');
}

function startLockTimer() {
    // Clear any existing timer first
    stopLockTimer();
    
    lockStartTime = Date.now();
    lockTimeRemaining = LOCK_DURATION;
    updateTimerDisplay();
    
    lockTimerInterval = setInterval(() => {
        // Calculate actual remaining time based on elapsed time
        const elapsed = Math.floor((Date.now() - lockStartTime) / 1000);
        lockTimeRemaining = Math.max(0, LOCK_DURATION - elapsed);
        updateTimerDisplay();
        
        if (lockTimeRemaining <= 0) {
            clearInterval(lockTimerInterval);
            lockTimerInterval = null;
            logMessage('Lock timer expired!', 'error');
            alert('Timeout due to inactivity. Please try again.');
            cancelPayment();
        }
    }, 1000);
}

function updateTimerDisplay() {
    const minutes = Math.floor(lockTimeRemaining / 60);
    const seconds = lockTimeRemaining % 60;
    document.getElementById('lock-timer').textContent = 
        `${minutes}:${seconds.toString().padStart(2, '0')}`;
}

function stopLockTimer() {
    if (lockTimerInterval) {
        clearInterval(lockTimerInterval);
        lockTimerInterval = null;
    }
    lockStartTime = null;
}

async function confirmPayment() {
    stopLockTimer();
    await confirmBooking();
}

async function cancelPayment() {
    stopLockTimer();
    await unlockSeats();
    await loadSeats(currentShow.id);
    showSection('seats-section');
    logMessage('Payment cancelled - seats released', 'info');
}

function showConfirmation(bookingId, seats, amount) {
    stopLockTimer();
    document.getElementById('booking-id').textContent = bookingId;
    document.getElementById('confirmed-seats').textContent = seats.join(', ');
    document.getElementById('confirmed-amount').textContent = '₹' + amount;
    showSection('confirmation-section');
}

function resetApp() {
    stopLockTimer();
    selectedSeats = [];
    currentShow = null;
    showSection('movies-section');
    loadMovies();
}

// ============== UI Helpers ==============
function showLoading(text) {
    document.getElementById('loading-text').textContent = text;
    document.getElementById('loading-modal').classList.add('active');
}

function hideLoading() {
    document.getElementById('loading-modal').classList.remove('active');
}

function logMessage(message, type = 'info') {
    const logContent = document.getElementById('log-content');
    const timestamp = new Date().toLocaleTimeString();
    
    const entry = document.createElement('div');
    entry.className = `log-entry ${type}`;
    entry.textContent = `[${timestamp}] ${message}`;
    
    logContent.insertBefore(entry, logContent.firstChild);
    
    // Keep only last 50 entries
    while (logContent.children.length > 50) {
        logContent.removeChild(logContent.lastChild);
    }
}

// Auto-refresh seats every 10 seconds, only when tab is visible
setInterval(() => {
    if (document.visibilityState === 'visible' && currentShow && !document.getElementById('loading-modal').classList.contains('active')) {
        loadSeats(currentShow.id, true); // preserve selection during refresh
    }
}, 10000);
