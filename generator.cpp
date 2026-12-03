// generates a version 1 qr code for the given url
#include <iostream>
#include <cstdint>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

using namespace std;

// upto version 5
const vector<int> capacity = {17, 32, 53, 78, 106};
const vector<int> data_codewords = {19, 34, 55, 80, 108};
const vector<int> ecc_capacity = {7, 10, 15, 20, 26};
const vector<pair<int, int>> alignment_positions = {
    {},         // Version 1
    {18, 18}, // Version 2
    {22, 22}, // Version 3
    {26, 26}, // Version 4
    {30, 30}, // Version 5
};
int version;
int qr_size;

void draw_finder_pattern(vector<vector<int>>& qr, vector<vector<int>>& reserved, int row, int col) {
    for (int i = 0;i < 7;i++) {
        for (int j = 0;j < 7;j++) {
            reserved[row+i][col+j] = 1;
            if (i == 0 || i == 6) {
                qr[row+i][col+j] = 1;
            } else if (i == 1 || i == 5) {
                if (j == 0 || j == 6) {
                    qr[row+i][col+j] = 1;
                } else {
                    qr[row+i][col+j] = 0;
                }
            } else {
                if (j == 1 || j == 5) {
                    qr[row+i][col+j] = 0;
                } else {
                    qr[row+i][col+j] = 1;
                }
            }
        }
    }
}

void draw_separator(vector<vector<int>>& qr, vector<vector<int>>& reserved, int row, int col) {
    //row and col are starting positions of a finder pattern
    if (col-1 > 0) {
        for (int i = -1;i < 8;i++) {
            if (row+i < 0 || row+i > qr_size - 1) {continue;}
            qr[row+i][col-1] = 0;
            reserved[row+i][col-1] = 1;
        }
    } else {
        for (int i = -1;i < 8;i++) {
            if (row+i < 0 || row+i > qr_size - 1) {continue;}
            qr[row+i][col+7] = 0;
            reserved[row+i][col+7] = 1;
        }
    }

    if (row-1 > 0) {
        for (int j = -1;j < 8;j++) {
            if (col+j < 0 || col+j > qr_size - 1) {continue;}
            qr[row-1][col+j] = 0;
            reserved[row-1][col+j] = 1;
        }
    } else {
        for (int j = -1;j < 8;j++) {
            if (col+j < 0 || col+j > qr_size - 1) {continue;}
            qr[row+7][col+j] = 0;
            reserved[row+7][col+j] = 1;
        }
    }
}

void draw_timing_pattern(vector<vector<int>>& qr, vector<vector<int>>& reserved) {
    int row = 6, col = 6;

    for (int i = 8;i < qr_size - 8;i++) {
        qr[i][col] = (i+1)%2;
        reserved[i][col] = 1;
    }

    for (int i = 8;i < qr_size - 8;i++) {
        qr[row][i] = (i+1)%2;
        reserved[col][i] = 1;
    }
}

void draw_alignment_pattern(pair<int, int> coords, vector<vector<int>>& qr, vector<vector<int>>& reserved) {
    int x = coords.first;
    int y = coords.second;

    for (int i = -2;i <= 2;i++) {
        for (int j = -2;j <= 2;j++) {
            reserved[x+i][y+j] = 1;
            if (i == -2 || i == 2) {
                qr[x+i][y+j] = 1;
            } else if (i == -1 || i == 1) {
                if (j == -2 || j == 2) {
                    qr[x+i][y+j] = 1;
                } else {
                    qr[x+i][y+j] = 0;
                }
            } else {
                if (j == -1 || j == 1) {
                    qr[x+i][y+j] = 0;
                } else {
                    qr[x +i][y+j] = 1;
                }
            }
        }
    }
}

void draw_format_information(vector<vector<int>>& qr, vector<vector<int>>& reserved, vector<int> format) {
    int col = 8, row = 8;
    int count = 0;

    //1st instance of format
    for (int i = 0;i <= 7;i++) {
        if(i == 6) {continue;}
        qr[row][i] = format[count];
        reserved[row][i] = 1;
        count++;
    }

    for (int i = 8;i >= 0;i--) {
        if(i == 6) {continue;}
        qr[i][col] = format[count];
        reserved[i][col] = 1;
        count++;
    }

    count = 0;
    //2nd instance of format
    for (int i = 0;i <= 6;i++) {
        qr[qr_size-1-i][col] = format[count];
        reserved[qr_size-1-i][col] = 1;
        count++;
    }

    for (int i = 7;i >= 0;i--) {
        qr[row][qr_size-1-i] = format[count];
        reserved[row][qr_size-1-i] = 1;
        count++;
    }

    qr[qr_size - 8][8] = 1;
    reserved[qr_size - 8][8] = 1;
}

vector<int> BCH_division(vector<int> dividend) {
    //this divisor is derived from a generator polynomial
    vector<int> divisor = {1,0,1,0,0,1,1,0,1,1,1};

    for (int i = 0; i <= dividend.size() - divisor.size(); i++) {
        if (dividend[i] == 1) {
            for (int j = 0; j < divisor.size(); j++) {
                dividend[i + j] ^= divisor[j];
            }
        }
    }

    vector<int> remainder(dividend.end() - 10, dividend.end());

    return remainder;
}

void generate_format_information(vector<vector<int>>& qr, vector<vector<int>>& reserved) {
    //mask indicator 000
    //error correction indicator 01
    //15 bit format info
    vector<int> format = {0, 1, 0, 0 ,0};
    vector<int> mask = {1,0,1,0,1,0,0,0,0,0,1,0,0,1,0};

    for (int i = 0;i < 10;i++) {
        format.push_back(0);
    }

    vector<int> BCH_bits = BCH_division(format);

    for (int i = 0;i < 10;i++) {
        format[i + 5] = BCH_bits[i];
    }

    for(int i = 0;i < 15;i++) {
        format[i] = format[i] ^ mask[i];
    }

    draw_format_information(qr, reserved, format);
}

uint8_t gfMultiply(uint8_t x, uint8_t y) {
    uint8_t result = 0;
    for (int i = 0; i < 8; i++) {
        if (y & 1) {result = result ^ x;}
        bool highBit = x & 0x80;
        x <<= 1;

        if (highBit) {x = x ^ 0x1D;}

        y >>= 1;
    }
    return result;
}

vector<uint8_t> rsGenerator(int degree) {
    vector<uint8_t> result = {1};
    uint8_t root = 1;

    for (int i = 0; i < degree; i++) {
        vector<uint8_t> next(result.size() + 1, 0);

        for (int j = 0; j < result.size(); j++) {
            next[j] ^= result[j];
            next[j + 1] ^= gfMultiply(result[j], root);
        }

        result = next;
        root = gfMultiply(root, 2);
    }
    return result;
}

vector<uint8_t> rsRemainder(const vector<uint8_t>& data, const vector<uint8_t>& generator) {
    int degree = generator.size() - 1;
    vector<uint8_t> result(degree, 0);

    for (uint8_t byte : data) {
        uint8_t factor = byte ^ result[0];

        for (int i = 0; i < degree - 1; i++) {
            result[i] = result[i + 1] ^ gfMultiply(generator[i + 1], factor);
        }

        result[degree - 1] = gfMultiply(generator[degree], factor);
    }
    return result;
}

void place_data(vector<vector<int>>& qr, vector<int> data) {
    int col = qr_size - 1;
    int row = qr_size - 1;
    int count = 0;

    int i = row;
    int j = col;
    int incrementer = -1;
    int value;
    while (j >= 0) {
        if (j == 6) {j--;} // skip vertical timing column 6

        if (count >= data.size()) {
            value = 0;
            count = data.size();
        } else {value = data[count];}

        if (qr[i][j] == -1) {
            qr[i][j] = value;
            count++;
        }

        if (count >= data.size()) {
            value = 0;
            count = data.size();
        } else {value = data[count];}

        if (j > 0 && qr[i][j-1] == -1) {
            qr[i][j-1] = value;
            count++;
        }

        i += incrementer;
        if (i < 0 || i > qr_size - 1) {
            incrementer *= -1;
            j = j - 2;
            i += incrementer;
        }
    }
}
 
void apply_mask(vector<vector<int>>& qr, vector<vector<int>>& reserved, int mask) {
    //mask 0
    for (int i = 0;i < qr_size;i++) {
        for (int j = 0;j < qr_size;j++) {
            if (reserved[i][j] == 0 && (i + j)%2 == 0) {
                if (qr[i][j] == 1) {qr[i][j] = 0;}
                else {qr[i][j] = 1;}
            }
        }
    }
}

int get_version(int length) {
    for (int i = 0;i < capacity.size();i++) {
        if (length <= capacity[i]) {
            return i + 1;
        }
    }
    return 0;
}

vector<uint8_t> encode_url(string url) {
    vector<int> bits;
    // Mode indicator: Byte mode (0100)
    bits.insert(bits.end(), {0, 1, 0, 0});

    int length = url.size();

    for (int i = 7; i >= 0; i--) {
        bits.push_back((length >> i) & 1);
    }

    // Actual URL data (8 bits per character)
    for (int i = 0;i < url.length();i++) {
        for (int j = 7; j >= 0; j--) {
            bits.push_back((url[i] >> j) & 1);
        }
    }

    // Terminator (up to 4 zero bits)
    for (int i = 0; i < 4 && bits.size() < data_codewords[version - 1] * 8; i++) {
        bits.push_back(0);
    }

    // Align to a byte boundary
    while (bits.size() % 8 != 0) {
        bits.push_back(0);
    }

    // Convert bits into bytes
    vector<uint8_t> data;

    for (int i = 0; i < bits.size(); i += 8) {
        uint8_t byte = 0;

        for (int j = 0; j < 8; j++) {
            byte = (byte << 1) | bits[i + j];
        }

        data.push_back(byte);
    }

    // Add padding codewords
    uint8_t pad = 0xEC;

    while (data.size() < data_codewords[version - 1]) {
        data.push_back(pad);
        pad = (pad == 0xEC) ? 0x11 : 0xEC;
    }

    return data;
}

void initialise_qr(vector<vector<int>>& qr, vector<vector<int>>& reserved, vector<uint8_t> data) {
    //finder patterns are at (0, 0), (0, qr_size - 7) and (qr_size - 7, 0)

    //initialise separators
    draw_separator(qr, reserved, 0, 0);
    draw_separator(qr, reserved, 0, qr_size - 7);
    draw_separator(qr, reserved, qr_size - 7, 0);
    
    //initialise finder patterns
    draw_finder_pattern(qr, reserved, 0, 0);
    draw_finder_pattern(qr, reserved, 0, qr_size - 7);
    draw_finder_pattern(qr, reserved, qr_size - 7, 0);
    
    //initialise timing patterns
    draw_timing_pattern(qr, reserved);

    //draw alignment pattern if version is not 1
    if (version != 1) {draw_alignment_pattern(alignment_positions[version - 1], qr, reserved);}
    
    //initialise format information
    generate_format_information(qr, reserved);
    
    while (data.size() < data_codewords[version - 1]) {
        data.push_back(0);
    }
    
    vector<uint8_t> generator = rsGenerator(ecc_capacity[version - 1]);
    vector<uint8_t> ecc = rsRemainder(data, generator);
    
    //append these ecc terms into data
    for (int i = 0;i < ecc.size();i++) {
        data.push_back(ecc[i]);
    }
    
    //converting data from bytes into bits
    vector<int> bits;
    for (int i = 0;i < data.size();i++) {
        for (int j = 7; j >= 0; j--) {
            bits.push_back((data[i] >> j) & 1);
        }
    }
    
    //place data into the qr
    place_data(qr, bits);
    
    //apply mask 0
    int mask = 0;
    apply_mask(qr, reserved, mask);
}

void print_qr(vector<vector<int>> qr) {
    for(int i = 0;i < 21;i++) {
        for(int j = 0;j < 21;j++) {
            cout << qr[i][j] << " ";
        }
        cout << endl;
    }
}

// converts the matrix into a scaled grayscale pixel array with a white quiet zone
vector<uint8_t> createQrPixelBuffer(const vector<vector<int>>& qr, int scale, int border) {
    int modules = static_cast<int>(qr.size());
    int imgSize = (modules + border * 2) * scale;
    
    // Fill entire image with 255 (white)
    vector<uint8_t> pixels(imgSize * imgSize, 255);

    for (int r = 0; r < modules; ++r) {
        for (int c = 0; c < modules; ++c) {
            if (qr[r][c] == 1) {
                int startY = (r + border) * scale;
                int startX = (c + border) * scale;

                for (int dy = 0; dy < scale; ++dy) {
                    for (int dx = 0; dx < scale; ++dx) {
                        pixels[(startY + dy) * imgSize + (startX + dx)] = 0;
                    }
                }
            }
        }
    }
    return pixels;
}

// writes the pixel buffer to a PNG file
bool exportMatrixToPng(vector<vector<int>>& qr, const string& filename, int scale = 10, int border = 4) {
    if (qr.empty() || qr.size() != qr[0].size()) return false;

    int imgSize = (static_cast<int>(qr.size()) + border * 2) * scale;
    vector<uint8_t> pixels = createQrPixelBuffer(qr, scale, border);

    return stbi_write_png(filename.c_str(), imgSize, imgSize, 1, pixels.data(), imgSize) != 0;
}

int main() {
    string url;
    cout << "URL to QR converter" << endl;
    cout << "Enter URL/msg : ";
    getline(cin, url);
    cout << endl;
    cout << "Generating QR code" << endl << endl;

    version = get_version(url.length());
    if (version == 0) {
        cout << "Too long for qr version 1-5" << endl;
        return 1;
    }
    qr_size = 17 + 4 * version;

    vector<vector<int>> qr(qr_size, vector<int>(qr_size, -1));
    vector<vector<int>> reserved(qr_size, vector<int>(qr_size, 0));

    vector<uint8_t> data = encode_url(url);
    initialise_qr(qr, reserved, data);

    cout << "version " << version << " QR code generated successfully" << endl;
    cout << "Test using \"zbarimg qrcode.png\"" << endl;
    // print_qr(qr);
    
    exportMatrixToPng(qr, "qrcode.png");
    return 0;
}