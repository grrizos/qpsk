#include <cmath>
#include <stdio.h>
#include <vector>
#include <complex>
#include <stdlib.h>
#include <random>
#include <iostream>
#include <list>
#include <omp.h>
#include <chrono>
// #include <fftw3.h>
const float pi = 3.14159265359f;
///NOTES HOW I PROCEEDED TO THE PROJECT WAS
//     bits → QPSK modulate → OFDM IFFT → AWGN  → OFDM FFT → denoise → QPSK demodulate → bits

// The class for my QPSK modulator functions, first step to the project
class QPSK {
public:
    QPSK() {}
    ~QPSK() {}
    //the function to group the bits we "recieved" into pairs and then into QPSK symbols
    std::vector <std::complex<float>> modulate ( std::vector <bool>& bits );
    //Ffunction to demodulate the signal back to bits
    std::vector <bool> demodulate ( std::vector <std::complex<float>>& signal );
    //a simple function to simulate bits to transmitted to the qpsk
    std::vector <bool> bitgenerator(int num_bits);
    //a function for the denoise we will need after awgn
    std::complex <float> denoise (std::complex <float> c);
};
//The class for the awgn that will be the second step of the process
class AWGN {
public:
    AWGN() {}
    ~AWGN() {}
    std::default_random_engine gen;
    std::vector<std::complex<float>> add_noise(std::vector<std::complex<float>>& signal, const double stddev);
};
//THE class for BER
class BER {
   public:
    BER() {}
    ~BER() {}
    float counter ( std::vector <bool> original, std::vector <bool> received);
};

class OFDM {
   public:
    OFDM() {}
    ~OFDM() {}
    const int N = 64; // number of subcarriers
    std::vector <std::vector <std::complex <float>>> signal_splitter ( std::vector <std::complex<float>>& m_signal );
    std::vector <std::complex<float>> ofdm_modulate ( std::vector <std::complex<float>>& symbols );
    std::vector <std::complex<float>> ofdm_demodulate ( std::vector <std::complex<float>>& signal );
};

//-----------=====FUNCTIONS IMPLEMENTATIONS=====-----------------

//-----------------QPSK--------------------
//the function to MODULATE the bits we "recieved".
std::vector <std::complex<float>> QPSK::modulate ( std::vector <bool>& bits ){
    std::vector <std::complex<float>> modulated_signal = {};
    //lets check that the singal is in correct form
    if (bits.size() % 2 != 0) {
        std::cout << "Input bit vector must have an even number of elements." << std::endl;
        return modulated_signal;
    }
    //we are gonna convrt the bits to 4 phases which will be (π/4 3π/4 5π/4 7π/4)
    for (int i=0; i < bits.size(); i+=2){
        float phase = 0.0;
        if (bits[i] == 0 && bits[i+1] == 0){
            phase = (pi/4);
        }else if (bits[i] == 0 && bits[i+1] == 1) {
            phase = (3*pi/4);
        }else if (bits[i] == 1 && bits[i+1] == 0) {
            phase = (5*pi/4);
        }else if (bits[i] == 1 && bits[i+1] == 1) {
            phase = (7*pi/4);}
        // now that we have the phase that the pair holded, we generate a complex symbol in cons(φ) + i*sin(φ)
        std::complex <float> symbol (std::cos(phase), std::sin(phase));
        modulated_signal.push_back(symbol);
        }
    return modulated_signal;
}

//FUNCTION TO DEMODULATE THE SIGNAL BACK TO BITS
std::vector<bool> QPSK::demodulate(std::vector<std::complex<float>>& signal) {
    // 
    std::vector <bool> bits = {};
    for ( std::complex <float> &s : signal){
        //we get the real and imagn part of the complex I + i*Q
        //but we cant modulate yet because it has noise , we need ot clear the noise and then convert the In and Qn to bits
        s = denoise(s);
        //now we can get the real and imag part of the denoised signal
        float In = real(s);
        float Qn = imag(s);
        // int flag= 0;//???????maybe
        if (In > 0 && Qn > 0){
            bits.push_back(0);
            bits.push_back(0);
        }else if (In < 0 && Qn > 0) {
            bits.push_back(0);
            bits.push_back(1);
        }else if (In < 0 && Qn < 0) {
            bits.push_back(1);
            bits.push_back(0);
        }else if (In > 0 && Qn < 0) {
            bits.push_back(1);
            bits.push_back(1);
        }
    }
    return bits;
}

//a simple function to SIMULATE BITS to transmitted to the qpsk
std::vector<bool> QPSK::bitgenerator(int num_bits){
    std::vector <bool> bits;
    for (int i = 0; i < num_bits; i++){
        bits.push_back(rand() % 2);
    }
    return bits;
}

//a function for the DENOISE we will need after awgn
std::complex <float> QPSK::denoise (std::complex <float> c){                                                                                                                                    // 3rd quarter = -sqrt2/2 - sqrt2/2         4th quarter = +sqrt2/2 - sqrt2/2
    //create  variables to hold values of each quarter
    std::complex<float> q1(sqrt(2)/2, sqrt(2)/2);
    std::complex<float> q2(-sqrt(2)/2, sqrt(2)/2);
    std::complex<float> q3(-sqrt(2)/2, -sqrt(2)/2);
    std::complex<float> q4(sqrt(2)/2, -sqrt(2)/2);
    //calculate the error from each quarter to the recieved signal 
    float first_q = std::abs(c - q1);
    float second_q = std::abs(c - q2);
    float third_q = std::abs(c - q3);
    float fourth_q = std::abs(c - q4);
    //cretae list with all erros and find the min
    std::list<float> quarters = {first_q, second_q, third_q, fourth_q};
    quarters.sort();
    float min_error = quarters.front();
    //depending on the minimun error we return the coresponding quarter coordnated
    if (min_error == first_q){
        return q1;
    }else if (min_error == second_q){
        return q2;
    }else if (min_error == third_q){
        return q3;
    }else if (min_error == fourth_q){
        return q4;
    }
}

//-------------------------AWGN---------------------------
//The funvtion ot ADD_NOISE, it takes the signal which contains complex symbols generated from the QPSK and a user inputed variable for the noise, standard deviation
std::vector <std::complex<float>> AWGN::add_noise (std::vector <std::complex<float>>& signal, const double stddev){
    //NOTE:   
    //  mean -> Noise is centered around 0
    //  stddev-> Controls the "spread" of the noise values.
    float mean = 0.0; //since the mean in AWGN is 0
    std::normal_distribution<float> dist(mean, stddev);
    for ( std::complex <float> &s : signal){
    //here we gret the random parameters for the noise which is in complex format, according to the distribution created above
        float Inn = dist(gen);
        float Qnn = dist(gen);

        std::complex<float> noise ( Inn , Qnn );
        s += noise;
    }
    return signal; 
}

//-----------------------BER--------------------------
//a simple function to compare the signal send before the awgn and the signal after recieved.
float BER::counter ( std::vector <bool> original, std::vector <bool> received){
    int errors = 0;
    if (original.size() != received.size()){
        std::cout << " ~~ well... something went wrong ~~." << std::endl;
    }
    for (int i = 0; i < original.size(); i++){
        if (original[i] != received[i]){
            errors++;
        }
    }
    return float(errors)/float(original.size());
}
//----------------OFDM-----------------------------
//Function to split the modulated signal into 64sized blocks so each one can go throught the ofdm modulate function
std::vector<std::vector <std::complex<float>>> OFDM::signal_splitter ( std::vector <std::complex<float>>& m_signal ){
    //get the total size of the 2d vector
    int num_of_blocks = (m_signal.size()+63)/N ;
    //init the final vector of blocks for the ofdm_modulated
    std::vector<std::vector<std::complex<float>>> blocks; 
    //go to block by block, where its block has 64 symbols
    for (int i=0; i < num_of_blocks; i++){
        std::vector<std::complex<float>> inner_block;
        for (int j=0; j < N; j++){
            if ( (i*N + j) >= m_signal.size()){break;}
            //get the element by first going to the block it is in, and then add the distance from 0 element of that block
            std::complex <float> s = m_signal[i*N + j];
            inner_block.push_back(s);
        }
        //push the hole block of element in the according row of blocks.
        blocks.push_back(inner_block);
    }
    return blocks;
}

//Function for the IFFT calculations, named ofdm_modulation
std::vector<std::complex<float>> OFDM::ofdm_modulate ( std::vector <std::complex<float>>& symbols ){
    //sumbols is ONE block of 64 elements, inside blocks from signal_spliter
    const std::complex<float> j(0.0f, 1.0f);
    std::vector<std::complex<float>> time_domain (N); //preallocate memory
    //std::vector<std::complex<float>> time_domain(63); //prelocate space for 64 elements !!!!could do this for opt but need to change logic
    for (int n=0; n<N ;n++){
        //x[n] = (1/64) * sum_{k=0}^{63} X[k] * exp(j*2*pi*k*n/64)   //code for reference found on a forum
        std::complex<float> Sum (0.0f, 0.0f);
        //create the sum for each symbol of time_domain
        for (int k = 0; k < N; k++){
            Sum += symbols[k] * std::exp(j * 2.0f * pi * float(k) * float(n) / 64.0f);
        }
        time_domain[n]=((1.0f / 64.0f) * Sum);
    }
    return time_domain;
}

//function that need to do fft calculations, exact opposite of modulate
std::vector <std::complex<float>> OFDM::ofdm_demodulate ( std::vector <std::complex<float>>& time_domain_signal ){
    const std::complex<float> j(0.0f, -1.0f);
    std::vector <std::complex<float>> demodulated_signal (64);
    for (int n=0; n<64 ;n++){
        std::complex<float> Sum (0.0f, 0.0f);
        //create the sum for each symbol of modulated signal, by adding to sum using the fft formula
        for (int k = 0; k < 64; k++){
            Sum += time_domain_signal[k] * std::exp(j * 2.0f * pi * float(k) * float(n) / 64.0f);
        }
        demodulated_signal[n]=(Sum); //multiply by N which is 64
    }
    return demodulated_signal;

}

//----------------MAIN_WITHOUT IFFT/FFT---------------------
// int main(){
//     //first we create an instance of the QPSK class
//     QPSK qpsk;
//     //then we generate some bits to send
//     std::vector <bool> bits = qpsk.bitgenerator(1000000);
//     //then use the modulate function to convert the bits to complex symbols
//     std::vector <std::complex<float>> modulated_signal = qpsk.modulate(bits);
//     //now we create an instance of the AWGN class
//     AWGN awgn;
//     //we add noise to the modulated signal with a standard deviation of maybe 0.2
//     std::vector <std::complex<float>> noisy_signal = awgn.add_noise(modulated_signal, 0.4);
//     //now we demodulate the noisy signal back to bits
//     std::vector <bool> received_bits = qpsk.demodulate(noisy_signal);
//     //instance of the BER class
//     BER ber;
//     //we count the number of bit errors between the original and received bits
//     float bit_errors = ber.counter(bits, received_bits);
//     //finally we print the number of bit errors
//     std::cout << "Number of bit errors: " << bit_errors << std::endl;
//     //and each signal to compare and see what the awgn did
//     std::cout << "The noisy signal: ";
//     for (size_t i = 0; i < 10 && i < noisy_signal.size(); ++i) {
//         std::cout << noisy_signal[i] << " ";
//     }
//     std::cout << std::endl;

//     std::cout << "The modulated signal: ";
//     for (size_t i = 0; i < 10 && i < modulated_signal.size(); ++i) {
//         std::cout << modulated_signal[i] << " ";
//     }
//     std::cout << std::endl;
//     return 0;
// }

// //----------------MAIN_WITH IFFT/FFT---------------------
int main(){
    auto start = std::chrono::high_resolution_clock::now();
    omp_set_num_threads(8); // use 4 threads
    //first we create an instance of the QPSK class
    QPSK qpsk;
    //then we generate some bits to send
    std::vector <bool> bits = qpsk.bitgenerator(10000000);
    //then use the modulate function to convert the bits to complex symbols
    std::vector <std::complex<float>> modulated_signal = qpsk.modulate(bits);
    //then lets go thorugh the ofdm proccess
    OFDM ofdm;
    int num_blocks = (modulated_signal.size()+63)/64 ;
    //we split the signal into packs of 64
    std::vector<std::vector <std::complex<float>>> split_signal = ofdm.signal_splitter(modulated_signal);  // vector of blovks its contains 64 qpsk symbols
    std::vector <std::complex<float>> ofdm_signal ;  //this will contain all the time_domain blocks
    ofdm_signal.resize(num_blocks * 64); // preallocate space
    #pragma omp parallel for
    for (int i = 0; i < num_blocks; ++i) {
        std::vector<std::complex<float>> tx_block = ofdm.ofdm_modulate(split_signal[i]); // IFFT of one block, and tx_block is a vector of 64 time-domain saples.
        for (int j = 0; j < 64; ++j) {
            ofdm_signal[i * 64 + j] = tx_block[j]; // append block to final signal
        }
    }
    //now we create an instance of the AWGN class
    AWGN awgn;
    //we add noise to the splitted signal with a standard deviation, i raed that 0.05 is a good value for ofdm since amp ~ 1/64 since N=64
    std::vector <std::complex<float>> noisy_signal = awgn.add_noise(ofdm_signal, 0.05);
    //now we split the noisy ofdm_signal , and then we demodulate each time back to freq_format, and make it a vector again
    std::vector<std::vector<std::complex<float>>> split_signal2 = ofdm.signal_splitter(noisy_signal);
    std::vector <std::complex<float>> demodulated_ofdm_signal ;
    demodulated_ofdm_signal.resize(num_blocks * 64); // preallocate space
    #pragma omp parallel for
    for (int i = 0; i < num_blocks; ++i) {
    std::vector<std::complex<float>> rx_block = ofdm.ofdm_demodulate(split_signal2[i]); // FFT of one block, and rx_block is a vector of 64 frequency-domain saples.
        for(int j = 0; j < 64; ++j) {
            demodulated_ofdm_signal[i * 64 + j] = rx_block[j]; // append block to final signal
        }
    }
    //now we demodulate the demodulated_ofdm_signal into bits
    std::vector <bool> received_bits = qpsk.demodulate(demodulated_ofdm_signal);
    //safeguard in case of size missmatch
    if (received_bits.size() > bits.size()) {
        received_bits.resize(bits.size());
    }
    //instance of the BER class
    BER ber;
    //we count the number of bit errors between the original and received bits
    float bit_errors = ber.counter(bits, received_bits);
    auto stop = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(stop - start);
    std::cout << "Execution time: " << duration.count() << " ms" << std::endl;

    //finally we print the number of bit errors
    std::cout << "Number of bit errors: " << bit_errors << std::endl;
    std::cout << "The original bits: ";
    for (size_t i = 0; i < 10 && i < bits.size(); ++i) {
        std::cout << bits[i] << " ";
    }
    std::cout << std::endl;

    std::cout << "The modulated  QPSK signal: ";
    for (size_t i = 0; i < 10 && i < modulated_signal.size(); ++i) {
        std::cout << modulated_signal[i] << " ";
    }
    std::cout << std::endl;

    std::cout << "The OFDM modualted signal: ";
    for (size_t i = 0; i < 10 && i < ofdm_signal.size(); ++i) {
        std::cout << ofdm_signal[i] << " ";
    }
    std::cout << std::endl;

    std::cout << "The noisy signal: ";
    for (size_t i = 0; i < 15 && i < noisy_signal.size(); ++i) {
        std::cout << noisy_signal[i] << " ";
    }
    std::cout << std::endl;

    std::cout << "The demodulated OFDM signal: ";
    for (size_t i = 0; i < 10 && i < demodulated_ofdm_signal.size(); ++i) {
        std::cout << demodulated_ofdm_signal[i] << " ";
    }   
    std::cout << std::endl;

    std::cout << "The demodulated QPSK signal: ";
    for (size_t i = 0; i < 10 && i < received_bits.size(); ++i) {
        std::cout << received_bits[i] << " ";
    }
    std::cout << std::endl;


    return 0;
}
