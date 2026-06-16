#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_SIZE 1024
#define LOC_SIZE 10

typedef enum{
    NRZ_L, NRZ_I, MANCHESTER, DIFF_MANCHESTER, AMI
} LineCodeScheme;

typedef enum{
    NONE, B8ZS, HDB3
} ScramblingScheme;
 
typedef enum{
    PCM, DM
} ModulationTechnique;

char* convertToChar(int* string, int length){
    char* resp=(char *)malloc((length+1)*sizeof(char));
    for(int i=0;i<length;i++){
        if(string[i]==0)
            resp[i]='0';
        else
            resp[i]='1';
    }
    resp[length]='\0';
    return resp;
}

char* preprocess(const char* s){
    int len=strlen(s);
    char* processed=(char*)malloc((2*len+2)*sizeof(char));
    int j=0;
    processed[j++]='*';
    for(int i=0;i<len;i++){
        processed[j++]=s[i];
        processed[j++]='*';
    }
    processed[j]='\0';
    return processed;
}

void findLongestPalindromicSubstring(const char* s){
    char* str=preprocess(s);
    int len=strlen(str);
    int* P=(int*)malloc(len*sizeof(int));
    int C=0,R=0;
    int maxLen=0;
    int centerIndex=0;
    for(int i=0;i<len;i++){
        int mirror=2*C-i;
        if(i<R)
            P[i]=(R-i<P[mirror])?R-i:P[mirror];
        else
            P[i]=0;
        while(i+1+P[i]<len&&i-1-P[i]>=0&&str[i+1+P[i]]==str[i-1-P[i]])
            P[i]++;
        if(i+P[i]>R){
            C=i;
            R=i+P[i];
        }
        if(P[i]>maxLen) {
            maxLen=P[i];
            centerIndex=i;
        }
    }
    int start=(centerIndex-maxLen)/2;
    int palindromeLength=maxLen;
    printf("Longest palindromic substring: ");
    for(int i=0;i<palindromeLength;i++)
        printf("%c", s[start+i]);
    printf("\nLength: %d\n", palindromeLength);
    free(str);
    free(P);
}

int* getInput(char* input, int length){
    int* output=(int *)malloc(length*sizeof(int));
    for(int i=0;i<length;i++)
        output[i]=input[i]-'0';
    return output;
}

int find8(int* data, int start, int end){
    int numZero=0;
    for(int i=start;i<end;i++){
        if(data[i]==0){
            numZero++;
            if(numZero==8) return i-7;
        }
        else
            numZero=0;
    }
    return -1;
}

int* findLoc8(int *data, int length){
    int size=length+1;
    int* locs=(int *)malloc(size*sizeof(int));
    for(int i=0;i<size;i++)
        locs[i]=-1;
    int j=0;
    for(int i=0;i<length;){
        int loc=find8(data,i,length);
        if(loc==-1) break;
        locs[j]=loc;
        j++;
        i=loc+8;
    }
    for(int i=0;i<size;i++){
        if(locs[i]!=-1)
            locs[i]++;
    }
    return locs;
}

int find4(int* data, int start, int end){
    int numZero=0;
    for(int i=start;i<end;i++){
        if(data[i]==0){
            numZero++;
            if(numZero==4) return i-3;
        }
        else
            numZero=0;
    }
    return -1;
}

int* findLoc4(int *data, int length){
    int size=length+1;
    int* locs=(int *)malloc(size*sizeof(int));
    for(int i=0;i<size;i++)
        locs[i]=-1;
    int j=0;
    for(int i=0;i<length;){
        int loc=find4(data,i,length);
        if(loc==-1) break;
        locs[j]=loc;
        j++;
        i=loc+4;
    }
    for(int i=0;i<size;i++){
        if(locs[i]!=-1)
            locs[i]++;
    }
    return locs;
}

int* applyLineCoding(int *data, int length, LineCodeScheme scheme){
    int *output=(int *)malloc((length+1)*sizeof(int)); // We'll be going from 1 to length and not 0 to length-1
    int outputIndex=1;
    int flag=0;
    for(int i=0;i<length;i++){
        switch(scheme){
            case NRZ_L:
                output[outputIndex]=(data[i]==0)?-1:1;
                outputIndex++;
                break;
            case NRZ_I:
                output[0]=1;
                output[outputIndex]=(data[i]==0)?output[outputIndex-1]:(output[outputIndex-1]==1)?-1:1;
                outputIndex++;
                break;
            case MANCHESTER:
                output[outputIndex]=(data[i]==0)?-1:1;
                outputIndex++;
                break;
            case DIFF_MANCHESTER:
                output[0]=1;
                output[outputIndex]=(data[i]==0)?output[outputIndex-1]:(output[outputIndex-1]==-1)?1:-1;
                outputIndex++;
                break;
            case AMI:
                output[0]=0;
                if(data[i]==0)
                    output[outputIndex]=0;
                else{
                    if(flag==0){
                        output[outputIndex]=1;
                        flag=1;
                    }
                    else{
                        output[outputIndex]=-1;
                        flag=0;
                    }
                }
                outputIndex++;
                break;
        }
    }
    free(data);
    return output;
}

int* applyScrambling(int *data, int length, ScramblingScheme scheme){
    // Substitutions write up to locs[j]+7, so over-allocate to stay in bounds.
    int *output=(int *)malloc((2*length+16)*sizeof(int));
    int outputIndex=1;
    int flag=0;
    int* locs=NULL;
    int j=0;
    switch(scheme){
        case NONE:
            break;
        case B8ZS:
            j=0;
            locs=findLoc8(data, length);
            for(int i=0;i<length;i++){
                if(data[i]==0)
                    output[outputIndex]=0;
                else{
                    if(flag==0){
                        output[outputIndex]=1;
                        flag=1;
                    }
                    else{
                        output[outputIndex]=-1;
                        flag=0;
                    }
                }
                if(i==locs[j]){
                    output[locs[j]+3]=(flag==0)?1:-1; //output[locs[j]-1];
                    output[locs[j]+4]=-output[locs[j]+3];
                    output[locs[j]+6]=output[locs[j]+4];
                    output[locs[j]+7]=-output[locs[j]+6];
                    outputIndex+=7;
                    i+=6;
                }
                outputIndex++;
                if(locs[j]!=-1&&i>=locs[j]) j++;
            }
            free(locs);
            break;
        case HDB3:
            j=0;
            outputIndex=1;
            output[0]=0;
            locs=findLoc4(data, length);
            int mode=1;                         // Mode 0 would mean it is odd set and 1 even 
            int numberOfOnes=0;
            for(int i=0;i<length;i++){
                if(data[i]==0)
                    output[outputIndex]=0;
                else{
                    numberOfOnes++;
                    if(flag==0){
                        output[outputIndex]=1;
                        flag=1;
                    }
                    else{
                        output[outputIndex]=-1;
                        flag=0;
                    }
                }
                if(i==locs[j]-1){
                    mode=(numberOfOnes%2==0)?1:0;
                    if(mode==0){
                        output[locs[j]+3]=output[locs[j]-1];
                        numberOfOnes++;
                        if(flag==0) flag=1;
                        else flag=0;
                    }
                    else{
                        if(locs[j]-1==0){
                            output[locs[j]]=-1;
                            output[locs[j]+3]=-1;
                        }
                        else{
                            output[locs[j]]=-output[locs[j]-1];
                            output[locs[j]+3]=output[locs[j]];
                        }
                        numberOfOnes+=2;
                        if(flag==0) flag=1;
                        else flag=0;
                    }
                    outputIndex+=3;
                    i+=3;
                    j++;   
                }   
                outputIndex++;
            }     
            free(locs);
            break;
    }
    free(data);
    return output;
}

float roundDef(float val){
    if(val>3) return 3.5;
    else if(val<=3&&val>2) return 2.5;
    else if(val<=2&&val>1) return 1.5;
    else if(val<=1&&val>0) return 0.5;
    else if(val<=0&&val>-1) return -0.5;
    else if(val<=-1&&val>-2) return -1.5;
    else if(val<=-2&&val>-3) return -2.5;
    else return -3.5;
}

float* valuesNormalizer(float* samples, int length){
    float *output=(float *)malloc(length*sizeof(float));
    for(int i=0;i<length;i++)
        output[i]=roundDef(samples[i]);
    return output;
}

int* applyModulation(float *analogSignal, int length, ModulationTechnique technique){
    int codes[8][3]={{0,0,0},{0,0,1},{0,1,0},{0,1,1},
                  {1,0,0},{1,0,1},{1,1,0},{1,1,1}};
    float baseMap[]={-3.5,-2.5,-1.5,-0.5,0.5,1.5,2.5,3.5};
    int *output;
    int outputIndex=0;
    switch(technique){
        case PCM:
            output=(int *)malloc(length*3*sizeof(int));
            for(int i=0;i<length;i++){
                for(int j=0;j<8;j++){
                    if(baseMap[j]==analogSignal[i]){
                        int* temp=codes[j];
                        for(int k=0;k<3;k++){
                            output[outputIndex]=temp[k];
                            outputIndex++;
                        }
                    }
                }
            }
            break;
        case DM:
            output=(int *)malloc((length+2)*sizeof(int));
            for(int i=0;i<8;i++){
                if(baseMap[i]==analogSignal[0]){
                    int* temp=codes[i];
                    for(int k=0;k<3;k++){
                        output[outputIndex]=temp[k];
                        outputIndex++;
                    }
                }
            }
            for(int k=1;k<length;k++){
                if(analogSignal[k]<=analogSignal[k-1])
                    output[outputIndex]=0;
                else
                    output[outputIndex]=1;
                outputIndex++;
            }
            break;
    }
    free(analogSignal);
    return output;
}

void plotDigitalSignal(int *data, int length, LineCodeScheme scheme, ScramblingScheme scrambling){
    FILE *tempFile=fopen("digital_signal.dat", "w");
    if(!tempFile){
        printf("Error creating temporary file\n");
        return;
    }
    if(scheme==NRZ_I||scheme==NRZ_L||scheme==AMI||scrambling==HDB3||scrambling==B8ZS){
        for(int i=0;i<length+1;i++)
            fprintf(tempFile, "%d %d\n", i, data[i]);
        fclose(tempFile);
    }
    else{
        float j=0.5;
        for(int i=1;i<length+1;i++){
            int k;
            // For the last symbol there is no following bit; mirror data[i] so the
            // trace closes on its own level instead of adding a stray transition.
            int nextVal=(i+1<=length)?data[i+1]:-data[i];
            if(j==0.5)
                // First symbol: draw its first half from time 0 so the waveform
                // starts at the proper level (the later bits get their first half
                // from the previous iteration's trailing point).
                fprintf(tempFile, "0 %d\n%f %d\n%d %d\n", -data[i], j, data[i], i, k=(data[i]==-1&&nextVal==1)?-1:(data[i]==1&&nextVal==-1)?1:(data[i]==-1&&nextVal==-1)?1:-1);
            else
                fprintf(tempFile, "%f %d\n%d %d\n", j, data[i], i, k=(data[i]==-1&&nextVal==1)?-1:(data[i]==1&&nextVal==-1)?1:(data[i]==-1&&nextVal==-1)?1:-1);
            j+=1.0;
        }
        fclose(tempFile);
    }
    FILE *gnuplotScript=fopen("plot_digital_signal.gp", "w");
    fprintf(gnuplotScript, "set title \"Digital Signal: %s%s\"\n",
            scheme==NRZ_L?"NRZ-L":scheme==NRZ_I?"NRZ-I":scheme==MANCHESTER?"Manchester":
            scheme==DIFF_MANCHESTER?"Diff-Manchester":"AMI",
            scrambling!=NONE?(scrambling==B8ZS?" + B8ZS":" + HDB3"):"");
    fprintf(gnuplotScript, "set xlabel \"Time\"\n");
    fprintf(gnuplotScript, "set ylabel \"Amplitude\"\n");
    fprintf(gnuplotScript, "plot \"digital_signal.dat\" with steps lw 2 title \"Digital Signal\"\n");
    fprintf(gnuplotScript, "pause mouse close\n");
    fclose(gnuplotScript);
    fflush(stdout);
    pid_t pid=fork();
    if(pid==0){
        execlp("gnuplot", "gnuplot", "plot_digital_signal.gp", NULL);
        _exit(1);
    }
    else{
        int status;
        waitpid(pid, &status, 0);
    }
    remove("digital_signal.dat");
    remove("plot_digital_signal.gp");


}

int* decodeLineEncoding(int* data, int length, LineCodeScheme scheme){
    int *outputSignal=(int *)malloc(length*sizeof(int));
    int outputIndex=0;
    switch (scheme){
        case NRZ_L:
        for(int i=1;i<length;i++){
            if(data[i]==-1) outputSignal[outputIndex]=0;
            else outputSignal[outputIndex]=1;
            outputIndex++;
        }
        break;
        case NRZ_I:
        for(int i=1;i<length;i++){
            if(data[i]==data[i-1]) outputSignal[outputIndex]=0;
            else outputSignal[outputIndex]=1;
            outputIndex++;
        }
        break;
        case MANCHESTER:
        for(int i=1;i<length;i++){
            if(data[i]==-1) outputSignal[outputIndex]=0;
            else outputSignal[outputIndex]=1;
            outputIndex++;
        }
        break;
        case DIFF_MANCHESTER:
        for(int i=1;i<length;i++){
            if(data[i]==data[i-1]) outputSignal[outputIndex]=0;
            else outputSignal[outputIndex]=1;
            outputIndex++;
        }
        break;
        case AMI:
        for(int i=1;i<length;i++){
            if(data[i]==0) outputSignal[outputIndex]=0;
            else outputSignal[outputIndex]=1;
            outputIndex++;
        }
        break;
    }
    return outputSignal;
}


int main(){
    int* decode;
    int choice, length;
    int *outputSignal;
    LineCodeScheme lineCodeScheme;
    ScramblingScheme scramblingScheme;
    ModulationTechnique modulationTechnique;
    printf("Digital signal generation:\n");
    printf("1. Digital input\n");
    printf("2. Analog input\n");
    printf("Enter your choice: ");
    scanf("%d", &choice);
    if(choice==1){
        printf("Enter the digital input: ");
        char input[MAX_SIZE];
        scanf("%1023s", input);
        length=strlen(input);
        int* digitalInput=getInput(input,length);
        printf("Select line coding scheme:\n");
        printf("1. NRZ-L\n2. NRZ-I\n3. Manchester\n4. Differential Manchester\n5. AMI\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
        lineCodeScheme=(LineCodeScheme)(choice-1);
        if(lineCodeScheme!=AMI){
            outputSignal=applyLineCoding(digitalInput,length,lineCodeScheme);
            printf("Output signal: ");
            for(int i=1;i<=length;i++)
                printf("%d", outputSignal[i]);
            printf("\n");
            plotDigitalSignal(outputSignal,length,lineCodeScheme,NONE);
            findLongestPalindromicSubstring(input);
            decode=decodeLineEncoding(outputSignal,length+1,lineCodeScheme);
            printf("Decoded data: ");
            for(int i=0;i<length;i++)
                printf("%d", decode[i]);
            printf("\n");
            free(decode);
        }
        else{
            int scramblingChoice;
            printf("Do you need scrambling? (1 for yes, 0 for no): ");
            scanf("%d", &scramblingChoice);
            if(scramblingChoice){
                printf("Select scrambling scheme:\n");
                printf("1. B8ZS\n2. HDB3\n");
                printf("Enter your choice: ");
                scanf("%d", &choice);
                if(choice==1) scramblingScheme=B8ZS;
                else scramblingScheme=HDB3;
                outputSignal=applyScrambling(digitalInput, length, scramblingScheme);
                printf("Output signal: ");
                for(int i=1;i<=length;i++)
                    printf("%d", outputSignal[i]);
                printf("\n");
                plotDigitalSignal(outputSignal,length,lineCodeScheme,scramblingScheme);
                printf("\n");
                findLongestPalindromicSubstring(input);
            } 
            else{
                outputSignal=applyLineCoding(digitalInput, length, AMI);
                for(int i=1;i<length+1;i++)
                    printf("%d", outputSignal[i]);
                printf("\n");
                plotDigitalSignal(outputSignal,length,lineCodeScheme,NONE);
                findLongestPalindromicSubstring(input);
            }
        }
        free(outputSignal);
        //free(decode);
    }
    else{
        float rawInput[MAX_SIZE];
        printf("Enter the number of analog samples: ");
        scanf("%d", &length);
        if(length<1||length>MAX_SIZE){
            printf("Invalid number of samples (must be 1 to %d).\n", MAX_SIZE);
            return 1;
        }
        printf("Enter the analog input samples:\n");
        for(int i=0;i<length;i++)
            scanf("%f", &rawInput[i]);
        float *analogInput=valuesNormalizer(rawInput,length);
        printf("Select modulation technique:\n");
        printf("1. PCM\n2. Delta Modulation\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
        modulationTechnique=(ModulationTechnique)(choice - 1);
        int* outputModSignal=applyModulation(analogInput, length, modulationTechnique);
        printf("Output modulated signal: ");
        if(modulationTechnique==PCM){
            for(int i=0;i<3*length;i++)
                printf("%d", outputModSignal[i]);
            char* temp=convertToChar(outputModSignal,3*length);
            findLongestPalindromicSubstring(temp);
            free(temp);
            outputSignal=applyLineCoding(outputModSignal,length*3,NRZ_L);
            printf("\nOutput digital signal: ");
            for(int i=1;i<3*length+1;i++)
                printf("%d", outputSignal[i]);
            plotDigitalSignal(outputSignal,3*length,NRZ_L,NONE);
        }
        else{
            for(int i=0;i<length+2;i++)
                printf("%d", outputModSignal[i]);
            printf("\n");
            char* temp=convertToChar(outputModSignal,length+2);
            findLongestPalindromicSubstring(temp);
            free(temp);
            outputSignal=applyLineCoding(outputModSignal,length+2,NRZ_L);
            printf("\nOutput digital signal: ");
            for(int i=1;i<length+2+1;i++)
                printf("%d", outputSignal[i]);
            plotDigitalSignal(outputSignal,length+2,NRZ_L,NONE);
        }
        printf("\n");
        free(outputSignal);
    }
    return 0;
}
